// Window: basic system window using GLFW + Imgui.

#define GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_VULKAN

#include "sys/Window.h"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <vulkan/vulkan.h>

#include <iostream>
#include <utility>

#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_vulkan.h"
#include "vulkan/Context.h"
#include "core/XP.h"

namespace {

void imguiCheckVkResult(VkResult err) {
  if (err != VK_SUCCESS) {
    std::cerr << "[IMGUI-VK] Error: VkResult = " << err << std::endl;
  }
}

void glfwErrorCallback(int error, const char* description) {
  std::cerr << "[GLFW-" << error << "]: " << description << std::endl;
}

}  // namespace

namespace xp::sys {

Window::Window(xp::vulkan::Context* context,
               std::string          title,
               uint32_t             width,
               uint32_t             height)
    : m_context(context), m_swapchain(context) {
  glfwSetErrorCallback(glfwErrorCallback);
  if (!glfwInit()) {
    return;
  }
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  m_window = glfwCreateWindow(static_cast<int>(width),
                              static_cast<int>(height),
                              title.c_str(),
                              nullptr,
                              nullptr);
  if (!m_window || !glfwVulkanSupported()) {
    std::cerr << "[GLFW]: Vulkan Not Supported" << std::endl;
    if (m_window) {
      glfwDestroyWindow(m_window);
      m_window = nullptr;
    }
    return;
  }

  VkSurfaceKHR surface = VK_NULL_HANDLE;
  glfwCreateWindowSurface(*m_context->instance(), m_window, nullptr, &surface);
  m_surface.emplace(m_context->instance(), surface, nullptr);

  int w = 0, h = 0;
  glfwGetFramebufferSize(m_window, &w, &h);
  const vk::Extent2D extent{static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
  m_swapchain.setSurface(std::move(*m_surface));
  m_swapchain.createOrResize(extent);
  m_initialResizePending = true;

  // ImGui setup.
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForVulkan(m_window, true);
  ImGui_ImplVulkan_InitInfo initInfo{};
  initInfo.ApiVersion            = VK_API_VERSION_1_3;
  initInfo.Instance              = *m_context->instance();
  initInfo.PhysicalDevice        = *m_context->physicalDevice();
  initInfo.Device                = *m_context->device();
  initInfo.QueueFamily           = m_context->queueFamily();
  initInfo.Queue                 = *m_context->queue();
  initInfo.DescriptorPool        = *m_context->descriptorPool();
  initInfo.MinImageCount         = 2;
  initInfo.ImageCount            = m_swapchain.numImages();
  initInfo.CheckVkResultFn       = imguiCheckVkResult;
  initInfo.UseDynamicRendering   = true;
  const VkFormat swapchainFormat = static_cast<VkFormat>(m_swapchain.format());
  initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType =
      VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR;
  initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount =
      1;
  initInfo.PipelineInfoMain.PipelineRenderingCreateInfo
      .pColorAttachmentFormats = &swapchainFormat;
  ImGui_ImplVulkan_Init(&initInfo);
  // Fonts are uploaded automatically by the backend on the first NewFrame().
}

Window::~Window() {
  release();
}

bool Window::shouldClose() const {
  return m_window != nullptr && glfwWindowShouldClose(m_window) != 0;
}

bool Window::beginFrame() {
  if (!m_window || glfwWindowShouldClose(m_window) != 0) {
    return false;
  }
  glfwPollEvents();

  int width = 0, height = 0;
  glfwGetFramebufferSize(m_window, &width, &height);
  if (width <= 0 || height <= 0) {
    return false;
  }
  const vk::Extent2D extent{static_cast<uint32_t>(width),
                            static_cast<uint32_t>(height)};
  const bool         resized = m_resizePending ||
                               extent.width != m_swapchain.extent().width ||
                               extent.height != m_swapchain.extent().height;
  if (resized) {
    m_swapchain.createOrResize(extent);
    m_resizePending = false;
  }
  if (resized || m_initialResizePending) {
    notifyResize();
    m_initialResizePending = false;
  }

  ImGui_ImplVulkan_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  if (m_swapchain.acquire() == xp::vulkan::Swapchain::Result::OutOfDate) {
    m_resizePending = true;
    return false;
  }

  vk::ClearValue clearColor;
  clearColor.color.setFloat32({1.0f, 0.0f, 1.0f, 1.0f});
  m_swapchain.beginRendering(clearColor);
  return true;
}

void Window::endFrame() {
  ImGui::Render();
  ImDrawData* drawData = ImGui::GetDrawData();
  ImGui_ImplVulkan_RenderDrawData(drawData, *m_swapchain.commandBuffer());

  m_swapchain.endRenderingAndSubmit();
  if (m_swapchain.present() == xp::vulkan::Swapchain::Result::OutOfDate) {
    m_resizePending = true;
  }
}

void Window::notifyResize() {
  for (const auto& listener : m_resizeListeners) {
    listener(m_swapchain.extent(), m_swapchain.format());
  }
}

std::vector<std::string> Window::getRequiredInstanceExtensions() {
  glfwInit();
  std::vector<std::string> extensions;
  uint32_t                 count = 0;
  const char**             array = glfwGetRequiredInstanceExtensions(&count);
  for (uint32_t i = 0; i < count; ++i) {
    extensions.emplace_back(array[i]);
  }
  return extensions;
}

void Window::release() {
  if (m_window == nullptr) {
    return;
  }
  m_context->waitIdle();
  ImGui_ImplVulkan_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  m_swapchain.release();
  m_surface.reset();

  glfwDestroyWindow(m_window);
  m_window = nullptr;
  glfwTerminate();
}

}  // namespace xp::sys
