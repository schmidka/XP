#include "vulkan/Image.h"

#include <iostream>
#include <utility>

#include "vulkan/Context.h"
#include "core/XP.h"

namespace xp::vulkan {

Image::Image(Context* context) : m_context(context) {}

Image::~Image() {
  release();
}

Image::Image(Image&& other) noexcept
    : m_context(other.m_context),
      m_image(std::move(other.m_image)),
      m_memory(std::move(other.m_memory)),
      m_format(other.m_format),
      m_layout(other.m_layout),
      m_imageAspectMask(other.m_imageAspectMask),
      m_accessMask(other.m_accessMask),
      m_extent(other.m_extent) {}

Image& Image::operator=(Image&& other) noexcept {
  if (this != &other) {
    release();
    m_context         = other.m_context;
    m_image           = std::move(other.m_image);
    m_memory          = std::move(other.m_memory);
    m_format          = other.m_format;
    m_layout          = other.m_layout;
    m_imageAspectMask = other.m_imageAspectMask;
    m_accessMask      = other.m_accessMask;
    m_extent          = other.m_extent;
  }
  return *this;
}

void Image::createOrResize(vk::Extent2D extent, vk::Format format) {
  release();
  m_extent          = extent;
  m_format          = format;
  m_layout          = vk::ImageLayout::eUndefined;
  m_imageAspectMask = vk::ImageAspectFlagBits(0);
  m_accessMask      = vk::AccessFlagBits(0);

  vk::ImageCreateInfo info;
  info.imageType     = vk::ImageType::e2D;
  info.format        = m_format;
  info.extent        = vk::Extent3D{m_extent.width, m_extent.height, 1};
  info.mipLevels     = 1;
  info.arrayLayers   = 1;
  info.samples       = vk::SampleCountFlagBits::e1;
  info.tiling        = vk::ImageTiling::eOptimal;
  info.usage         = vk::ImageUsageFlagBits::eStorage |
                       vk::ImageUsageFlagBits::eTransferDst |
                       vk::ImageUsageFlagBits::eTransferSrc;
  info.sharingMode   = vk::SharingMode::eExclusive;
  info.initialLayout = m_layout;
  m_image.emplace(m_context->device(), info);

  const auto memReqs = m_context->device().getImageMemoryRequirements2(
      vk::ImageMemoryRequirementsInfo2{*m_image});
  vk::MemoryAllocateInfo allocInfo;
  allocInfo.allocationSize = memReqs.memoryRequirements.size;
  allocInfo.memoryTypeIndex =
      m_context->getMemoryType(memReqs.memoryRequirements.memoryTypeBits,
                               vk::MemoryPropertyFlagBits::eDeviceLocal);
  m_memory.emplace(m_context->device(), allocInfo);
  m_context->device().bindImageMemory2(
      {vk::BindImageMemoryInfo{*m_image, *m_memory, 0}});
}

void Image::clear(const vk::raii::CommandBuffer& buffer,
                  vk::ClearValue                 clearColor) {
  vk::ImageSubresourceRange range{vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
  buffer.clearColorImage(*m_image, m_layout, clearColor.color, {range});
}

void Image::copyFrom(const vk::raii::CommandBuffer& buffer,
                     const Image&                   source) {
  XP_ASSERT(m_extent == source.m_extent);
  vk::ImageCopy region;
  region.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
  region.srcSubresource.layerCount = 1;
  region.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
  region.dstSubresource.layerCount = 1;
  region.extent = vk::Extent3D{m_extent.width, m_extent.height, 1};
  buffer.copyImage(
      *source.m_image, source.m_layout, *m_image, m_layout, region);
}

vk::ImageMemoryBarrier Image::initMemoryBarrier() {
  vk::ImageMemoryBarrier barrier;
  barrier.oldLayout                       = m_layout;
  barrier.newLayout                       = m_layout;
  barrier.srcQueueFamilyIndex             = m_context->queueFamily();
  barrier.dstQueueFamilyIndex             = m_context->queueFamily();
  barrier.image                           = *m_image;
  barrier.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseMipLevel   = 0;
  barrier.subresourceRange.levelCount     = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount     = 1;
  barrier.srcAccessMask                   = m_accessMask;
  return barrier;
}

void Image::transition(const vk::raii::CommandBuffer& buffer,
                       const vk::ImageMemoryBarrier&  barrier,
                       vk::PipelineStageFlags         sourceStage,
                       vk::PipelineStageFlags         destinationStage) {
  buffer.pipelineBarrier(sourceStage,
                         destinationStage,
                         vk::DependencyFlagBits(0),
                         nullptr,
                         nullptr,
                         barrier);
  m_layout          = barrier.newLayout;
  m_imageAspectMask = barrier.subresourceRange.aspectMask;
  m_accessMask      = barrier.dstAccessMask;
}

void Image::release() {
  m_image.reset();
  m_memory.reset();
}

vk::raii::ImageView Image::makeView() {
  return makeView(m_format);
}

vk::raii::ImageView Image::makeView(vk::Format format) {
  vk::ImageViewCreateInfo info;
  info.image            = *m_image;
  info.viewType         = vk::ImageViewType::e2D;
  info.format           = format;
  info.components       = {vk::ComponentSwizzle::eR,
                           vk::ComponentSwizzle::eG,
                           vk::ComponentSwizzle::eB,
                           vk::ComponentSwizzle::eA};
  info.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
  return vk::raii::ImageView(m_context->device(), info);
}

}  // namespace xp::vulkan
