#pragma once

// Includes
#include <optional>
#include <vulkan/vulkan_raii.hpp>

#include "core/XP.h"

namespace xp::vulkan {

///////////////////////
// Forward declarations
class Context;

////////
// Image
//
// 2D image with layout tracking.
class Image {
public:
  explicit Image(Context* context);
  ~Image();

  // Disallow copying
  XP_NO_COPY(Image)
  Image(Image&& other) noexcept;
  Image& operator=(Image&& other) noexcept;

  // Create or recreate the image.
  void createOrResize(vk::Extent2D extent, vk::Format format);
  // Clear the image.
  void clear(const vk::raii::CommandBuffer& buffer, vk::ClearValue clearColor);
  // Copy the source image into this image.
  void copyFrom(const vk::raii::CommandBuffer& buffer, const Image& source);
  // Release the image and its memory.
  void release();

  // Create an image view for the image.
  vk::raii::ImageView makeView();
  vk::raii::ImageView makeView(vk::Format format);

  vk::Format           format() const { return m_format; }
  vk::ImageLayout      layout() const { return m_layout; }
  vk::Extent2D         extent() const { return m_extent; }
  vk::ImageAspectFlags imageAspectMask() const { return m_imageAspectMask; }

  // Build a barrier for the next layout transition.
  vk::ImageMemoryBarrier initMemoryBarrier();
  // Emit a layout transition and update the tracked layout.
  void transition(const vk::raii::CommandBuffer& buffer,
                  const vk::ImageMemoryBarrier&  barrier,
                  vk::PipelineStageFlags         sourceStage,
                  vk::PipelineStageFlags         destinationStage);

private:
  Context* m_context;

  std::optional<vk::raii::Image>        m_image;
  std::optional<vk::raii::DeviceMemory> m_memory;

  vk::Format           m_format          = vk::Format::eUndefined;
  vk::ImageLayout      m_layout          = vk::ImageLayout::eUndefined;
  vk::ImageAspectFlags m_imageAspectMask = vk::ImageAspectFlagBits(0);
  vk::AccessFlags      m_accessMask      = vk::AccessFlagBits(0);
  vk::Extent2D         m_extent          = {0, 0};
};

}  // namespace xp::vulkan
