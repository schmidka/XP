#include "vulkan/Context.h"

#include <iostream>
#include <utility>

#include "core/XP.h"

namespace xp::vulkan {
namespace {

#ifdef _DEBUG
VkBool32 VKAPI_ATTR
debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT      severity,
              vk::DebugUtilsMessageTypeFlagsEXT             type,
              const vk::DebugUtilsMessengerCallbackDataEXT* data,
              void*) {
  std::cerr << "[VULKAN:" << static_cast<int>(severity) << "] "
            << data->pMessageIdName << ": " << data->pMessage << std::endl;
  std::cerr.flush();
  // Do not break on validation messages: they are logged so the full list
  // can be seen in one run while the Vulkan code is being refactored.
  // Set a breakpoint here to investigate a specific error.
  return VK_FALSE;
}
#endif

}  // namespace

Context::Context(std::span<const std::string> instanceExtensions) {
  setup(instanceExtensions);
}

Context::~Context() {
  if (m_device) {
    m_device->waitIdle();
  }
}

void Context::setup(std::span<const std::string> instanceExtensions) {
  // Instance.
  {
    std::vector<const char*> extensions;
    extensions.reserve(instanceExtensions.size() + 1);
    for (const auto& ex : instanceExtensions) {
      extensions.push_back(ex.c_str());
    }

    vk::ApplicationInfo appInfo;
    appInfo.pApplicationName   = "hellmarch";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion         = VK_API_VERSION_1_3;

    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo      = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

#ifdef _DEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    const char* validationLayer        = "VK_LAYER_KHRONOS_validation";
    createInfo.enabledLayerCount       = 1;
    createInfo.ppEnabledLayerNames     = &validationLayer;
#endif

    m_instance.emplace(m_dispatch, createInfo);
  }

#ifdef _DEBUG
  {
    vk::DebugUtilsMessengerCreateInfoEXT info;
    info.messageSeverity = vk::DebugUtilsMessageSeverityFlagBitsEXT::eError |
                           vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
                           vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning;
    info.messageType     = vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                           vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                           vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance;
    info.pfnUserCallback = debugCallback;
    m_debugMessenger.emplace(*m_instance, info);
  }
#endif

  // Physical device: prefer discrete GPUs. The surface does not exist yet,
  // so presentation support is verified when the swapchain is created.
  {
    auto gpus = m_instance->enumeratePhysicalDevices();
    XP_ASSERT(!gpus.empty());

    int bestScore = -1;
    for (auto gpu : std::move(gpus)) {
      const auto props = gpu.getProperties();
      int        score = 0;
      switch (props.deviceType) {
        case vk::PhysicalDeviceType::eDiscreteGpu:
          score = 100;
          break;
        case vk::PhysicalDeviceType::eIntegratedGpu:
          score = 10;
          break;
        default:
          break;
      }
      uint32_t   family   = UINT32_MAX;
      const auto families = gpu.getQueueFamilyProperties();
      for (uint32_t i = 0; i < static_cast<uint32_t>(families.size()); ++i) {
        if ((families[i].queueFlags &
             (vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute)) ==
            (vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute)) {
          family = i;
          break;
        }
      }
      if (family == UINT32_MAX) {
        continue;
      }
      // Require dynamic rendering.
      auto features =
          gpu.getFeatures2<vk::PhysicalDeviceFeatures2,
                           vk::PhysicalDeviceDynamicRenderingFeatures>();
      if (!features.get<vk::PhysicalDeviceDynamicRenderingFeatures>()
               .dynamicRendering) {
        continue;
      }
      if (score > bestScore) {
        bestScore        = score;
        m_physicalDevice = gpu;
        m_queueFamily    = family;
      }
    }
    XP_ASSERT(m_physicalDevice && m_queueFamily != UINT32_MAX);
  }

  // Device: one queue, swapchain extension.
  {
    const float               priority = 1.0f;
    vk::DeviceQueueCreateInfo queueInfo;
    queueInfo.queueFamilyIndex = m_queueFamily;
    queueInfo.queueCount       = 1;
    queueInfo.pQueuePriorities = &priority;

    vk::PhysicalDeviceDynamicRenderingFeatures dynamicRendering;
    dynamicRendering.dynamicRendering = VK_TRUE;

    vk::PhysicalDeviceFeatures2 features2;
    features2.pNext = &dynamicRendering;

    const char*          swapchainExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    vk::DeviceCreateInfo createInfo;
    createInfo.queueCreateInfoCount    = 1;
    createInfo.pQueueCreateInfos       = &queueInfo;
    createInfo.enabledExtensionCount   = 1;
    createInfo.ppEnabledExtensionNames = &swapchainExtension;
    createInfo.pNext                   = &features2;

    m_device.emplace(*m_physicalDevice, createInfo);
    m_queue.emplace(m_device->getQueue(m_queueFamily, 0));
  }

  // Global descriptor pool (shared by renderers and ImGui).
  {
    std::vector<vk::DescriptorPoolSize> sizes = {
        {vk::DescriptorType::eSampler, 1000},
        {vk::DescriptorType::eCombinedImageSampler, 1000},
        {vk::DescriptorType::eSampledImage, 1000},
        {vk::DescriptorType::eStorageImage, 1000},
        {vk::DescriptorType::eUniformTexelBuffer, 1000},
        {vk::DescriptorType::eStorageTexelBuffer, 1000},
        {vk::DescriptorType::eUniformBuffer, 1000},
        {vk::DescriptorType::eStorageBuffer, 1000},
        {vk::DescriptorType::eUniformBufferDynamic, 1000},
        {vk::DescriptorType::eStorageBufferDynamic, 1000},
        {vk::DescriptorType::eInputAttachment, 1000},
    };
    vk::DescriptorPoolCreateInfo info;
    info.flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
    info.maxSets       = 1000 * static_cast<uint32_t>(sizes.size());
    info.poolSizeCount = static_cast<uint32_t>(sizes.size());
    info.pPoolSizes    = sizes.data();
    m_descriptorPool.emplace(*m_device, info);
  }

  {
    vk::CommandPoolCreateInfo info;
    info.queueFamilyIndex = m_queueFamily;
    info.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
    m_singleUsePool.emplace(*m_device, info);
  }
}

vk::raii::CommandBuffer Context::beginSingleUseCommands() {
  vk::CommandBufferAllocateInfo allocInfo;
  allocInfo.commandPool           = *m_singleUsePool;
  allocInfo.level                 = vk::CommandBufferLevel::ePrimary;
  allocInfo.commandBufferCount    = 1;
  auto                    buffers = m_device->allocateCommandBuffers(allocInfo);
  vk::raii::CommandBuffer buffer  = std::move(buffers.front());

  vk::CommandBufferBeginInfo beginInfo;
  beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
  buffer.begin(beginInfo);
  return buffer;
}

void Context::endSingleUseCommands(vk::raii::CommandBuffer buffer) {
  buffer.end();
  const vk::CommandBuffer cb = buffer;
  vk::SubmitInfo          submitInfo;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers    = &cb;
  auto fence = vk::raii::Fence(*m_device, vk::FenceCreateInfo{});
  m_queue->submit(submitInfo, *fence);
  XP_ASSERT(m_device->waitForFences({*fence}, VK_TRUE, UINT64_MAX) ==
            vk::Result::eSuccess);
  // Resetting the pool frees the command buffer; safe after the fence wait.
  m_singleUsePool->reset();
}

bool Context::isSurfaceSupported(const vk::raii::SurfaceKHR& surface) const {
  return m_physicalDevice->getSurfaceSupportKHR(m_queueFamily, surface) ==
         VK_TRUE;
}

vk::SurfaceCapabilitiesKHR Context::getSurfaceCapabilities(
    const vk::raii::SurfaceKHR& surface) const {
  return m_physicalDevice->getSurfaceCapabilitiesKHR(surface);
}

vk::SurfaceFormatKHR Context::selectSurfaceFormat(
    const vk::raii::SurfaceKHR& surface,
    std::span<const vk::Format> requestedFormats,
    vk::ColorSpaceKHR           requestedColorSpace) const {
  XP_ASSERT(!requestedFormats.empty());
  const auto available = m_physicalDevice->getSurfaceFormatsKHR(surface);
  for (const auto format : requestedFormats) {
    for (const auto& candidate : available) {
      if (candidate.format == format &&
          candidate.colorSpace == requestedColorSpace) {
        return candidate;
      }
    }
  }
  XP_ASSERT(false);
  return vk::SurfaceFormatKHR{};
}

uint32_t Context::getMemoryType(uint32_t                memoryTypeBits,
                                vk::MemoryPropertyFlags properties) const {
  const auto memProperties = m_physicalDevice->getMemoryProperties();
  for (uint32_t i = 0; i < memProperties.memoryTypeCount; ++i) {
    const bool hasProperties =
        (memProperties.memoryTypes[i].propertyFlags & properties) == properties;
    if ((memoryTypeBits & (1u << i)) != 0 && hasProperties) {
      return i;
    }
  }
  XP_ASSERT(false);
  return UINT32_MAX;
}

}  // namespace xp::vulkan
