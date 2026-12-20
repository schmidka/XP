#pragma once

// Includes
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

#include "core/XP.h"

namespace xp::vulkan {

//////////
// Context
//
// Top level vulkan state: instance, physical device, device, and a single
// queue (graphics + compute + present). Owns the global descriptor pool and
// a command pool for single-use work.
class Context {
public:
  explicit Context(std::span<const std::string> instanceExtensions);
  ~Context();

  // Disallow copying or moving
  XP_NO_COPY(Context)
  XP_NO_MOVE(Context)

  const vk::raii::Instance&       instance() const { return *m_instance; }
  const vk::raii::PhysicalDevice& physicalDevice() const {
    return *m_physicalDevice;
  }
  const vk::raii::Device&         device() const { return *m_device; }
  const vk::raii::Queue&          queue() const { return *m_queue; }
  uint32_t                        queueFamily() const { return m_queueFamily; }
  const vk::raii::DescriptorPool& descriptorPool() const {
    return *m_descriptorPool;
  }

  // Wait for all work on the device to complete.
  void waitIdle() const { m_device->waitIdle(); }

  // Begin recording single-use commands on the single queue.
  vk::raii::CommandBuffer beginSingleUseCommands();
  // Submit the single-use command buffer and wait for it to complete.
  void endSingleUseCommands(vk::raii::CommandBuffer buffer);

  // Surface helpers.
  bool isSurfaceSupported(const vk::raii::SurfaceKHR& surface) const;
  vk::SurfaceCapabilitiesKHR getSurfaceCapabilities(
      const vk::raii::SurfaceKHR& surface) const;
  vk::SurfaceFormatKHR selectSurfaceFormat(
      const vk::raii::SurfaceKHR& surface,
      std::span<const vk::Format> requestedFormats,
      vk::ColorSpaceKHR           requestedColorSpace) const;
  uint32_t getMemoryType(uint32_t                memoryTypeBits,
                         vk::MemoryPropertyFlags properties) const;

private:
  // Declaration order is destruction order (reversed): the device must die
  // before the physical device and instance, the debug messenger before
  // the instance. Members are created in setup() in the opposite order.
  vk::raii::Context                               m_dispatch;
  std::optional<vk::raii::Instance>               m_instance;
  std::optional<vk::raii::DebugUtilsMessengerEXT> m_debugMessenger;
  std::optional<vk::raii::PhysicalDevice>         m_physicalDevice;
  std::optional<vk::raii::Device>                 m_device;
  std::optional<vk::raii::Queue>                  m_queue;
  std::optional<vk::raii::DescriptorPool>         m_descriptorPool;
  std::optional<vk::raii::CommandPool>            m_singleUsePool;

  uint32_t m_queueFamily = UINT32_MAX;

  // Create the instance, physical device, device, and pools.
  void setup(std::span<const std::string> instanceExtensions);
};

}  // namespace xp::vulkan
