#pragma once

// Includes
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

#include "core/XP.h"

namespace xp::vulkan {

///////////////////////
// Forward declarations
class Context;

////////////
// Swapchain
//
// Swapchain with dynamic rendering.
class Swapchain {
public:
  static constexpr uint32_t kFramesInFlight = 2;

  enum class Result { Ok, OutOfDate };

  explicit Swapchain(Context* context);
  ~Swapchain();

  // Disallow copying or moving
  XP_NO_COPY(Swapchain)
  XP_NO_MOVE(Swapchain)

  // Attach the surface this swapchain presents to.
  void setSurface(vk::raii::SurfaceKHR&& surface) {
    m_surface.emplace(std::move(surface));
  }

  vk::Format   format() const { return m_format; }
  vk::Extent2D extent() const { return m_extent; }
  uint32_t numImages() const { return static_cast<uint32_t>(m_views.size()); }
  const vk::raii::CommandBuffer& commandBuffer() const {
    return *slot().commandBuffer;
  }

  // Create or recreate the swapchain.
  void createOrResize(vk::Extent2D extent);

  // Acquire the next image and begin its command buffer.
  Result acquire();

  // Begin rendering on the acquired image, clearing it.
  void beginRendering(vk::ClearValue clearColor);

  // End rendering and submit the frame.
  void endRenderingAndSubmit();

  // Present the acquired image.
  Result present();

  // Release the swapchain and its frame slots.
  void release();

private:
  // Per-frame-in-flight state. A slot is only reused after its fence
  // signals, so semaphores are never reused while still in use.
  struct FrameSlot {
    std::optional<vk::raii::CommandPool>   pool;
    std::optional<vk::raii::CommandBuffer> commandBuffer;
    std::optional<vk::raii::Fence>     fence;  // signaled when submit completes
    std::optional<vk::raii::Semaphore> imageAvailable;  // signaled by acquire
    std::optional<vk::raii::Semaphore> renderFinished;  // signaled by submit
  };

  Context* m_context;

  std::optional<vk::raii::SurfaceKHR>   m_surface;
  std::optional<vk::raii::SwapchainKHR> m_swapchain;
  vk::Format                            m_format = vk::Format::eUndefined;
  vk::Extent2D                          m_extent = {UINT32_MAX, UINT32_MAX};

  std::vector<vk::Image>           m_images;
  std::vector<vk::ImageLayout>     m_imageLayouts;  // tracked per image
  std::vector<vk::raii::ImageView> m_views;
  std::vector<FrameSlot>           m_slots;
  uint32_t                         m_currentSlot   = 0;
  uint32_t                         m_imageIndex    = 0;
  vk::Image                        m_acquiredImage = {};

  FrameSlot&       slot() { return m_slots[m_currentSlot]; }
  const FrameSlot& slot() const { return m_slots[m_currentSlot]; }

  // Release images, views, and frame slots (not the swapchain itself).
  void releaseStateSpecific();
};

}  // namespace xp::vulkan
