#include "vulkan/Swapchain.h"

#include <array>
#include <utility>

#include "vulkan/Context.h"
#include "core/XP.h"

namespace xp::vulkan {

Swapchain::Swapchain(Context* context) : m_context(context) {}

Swapchain::~Swapchain() {
  release();
}

void Swapchain::createOrResize(vk::Extent2D extent) {
  if (m_swapchain && extent.width == m_extent.width &&
      extent.height == m_extent.height) {
    return;
  }
  if (!m_surface || !m_context->isSurfaceSupported(*m_surface)) {
    return;
  }

  // Recreate from a quiescent state: nothing may still be using the old
  // swapchain images, views, or command buffers.
  m_context->waitIdle();
  releaseStateSpecific();

  const auto       caps = m_context->getSurfaceCapabilities(*m_surface);
  const std::array preferredFormats = {vk::Format::eB8G8R8A8Unorm,
                                       vk::Format::eR8G8B8A8Srgb,
                                       vk::Format::eB8G8R8Srgb,
                                       vk::Format::eR8G8B8Srgb};
  m_format =
      m_context
          ->selectSurfaceFormat(
              *m_surface, preferredFormats, vk::ColorSpaceKHR::eSrgbNonlinear)
          .format;

  vk::SwapchainCreateInfoKHR info;
  info.surface       = *m_surface;
  info.minImageCount = std::max(2u, caps.minImageCount);
  if (caps.maxImageCount > 0) {
    info.minImageCount = std::min(info.minImageCount, caps.maxImageCount);
  }
  info.imageFormat     = m_format;
  info.imageColorSpace = vk::ColorSpaceKHR::eSrgbNonlinear;
  info.imageExtent =
      (caps.currentExtent.width == UINT32_MAX) ? extent : caps.currentExtent;
  info.imageArrayLayers = 1;
  info.imageUsage       = vk::ImageUsageFlagBits::eColorAttachment;
  info.imageSharingMode = vk::SharingMode::eExclusive;
  info.preTransform     = caps.currentTransform;
  info.compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque;
  info.presentMode      = vk::PresentModeKHR::eFifo;
  info.clipped          = VK_TRUE;

  m_extent = info.imageExtent;
  m_swapchain.emplace(m_context->device(), info);

  m_images = m_swapchain->getImages();
  m_imageLayouts.assign(m_images.size(), vk::ImageLayout::eUndefined);
  const auto& images = m_images;
  m_views.reserve(images.size());
  for (const auto& image : images) {
    vk::ImageViewCreateInfo viewInfo;
    viewInfo.image            = image;
    viewInfo.viewType         = vk::ImageViewType::e2D;
    viewInfo.format           = m_format;
    viewInfo.subresourceRange = {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};
    m_views.emplace_back(m_context->device(), viewInfo);
  }

  m_slots.clear();
  m_slots.reserve(kFramesInFlight);
  for (uint32_t i = 0; i < kFramesInFlight; ++i) {
    FrameSlot                 s;
    vk::CommandPoolCreateInfo poolInfo;
    poolInfo.queueFamilyIndex = m_context->queueFamily();
    poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
    s.pool.emplace(m_context->device(), poolInfo);

    vk::CommandBufferAllocateInfo allocInfo;
    allocInfo.commandPool        = *s.pool;
    allocInfo.level              = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = 1;
    auto buffers = m_context->device().allocateCommandBuffers(allocInfo);
    s.commandBuffer.emplace(std::move(buffers.front()));

    vk::FenceCreateInfo fenceInfo;
    fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
    s.fence.emplace(m_context->device(), fenceInfo);
    s.imageAvailable.emplace(m_context->device(), vk::SemaphoreCreateInfo{});
    s.renderFinished.emplace(m_context->device(), vk::SemaphoreCreateInfo{});
    m_slots.push_back(std::move(s));
  }
  m_currentSlot = 0;
}

Swapchain::Result Swapchain::acquire() {
  auto& s = slot();
  XP_ASSERT(m_context->device().waitForFences({*s.fence}, VK_TRUE,
                                              UINT64_MAX) == vk::Result::eSuccess);

  const auto [result, imageIndex] =
      m_swapchain->acquireNextImage(UINT64_MAX, *s.imageAvailable, nullptr);
  if (result == vk::Result::eErrorOutOfDateKHR ||
      result == vk::Result::eSuboptimalKHR) {
    return Result::OutOfDate;
  }
  m_imageIndex    = imageIndex;
  m_acquiredImage = m_images[m_imageIndex];

  m_context->device().resetFences({*s.fence});
  s.pool->reset();
  s.commandBuffer->begin(vk::CommandBufferBeginInfo{});
  return Result::Ok;
}

void Swapchain::beginRendering(vk::ClearValue clearColor) {
  // Transition the acquired image into eGeneral (from UNDEFINED on first
  // use, PRESENT_SRC_KHR after a previous present).
  vk::ImageMemoryBarrier barrier;
  barrier.oldLayout     = m_imageLayouts[m_imageIndex];
  barrier.newLayout     = vk::ImageLayout::eGeneral;
  barrier.srcAccessMask = vk::AccessFlagBits(0);
  barrier.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
  barrier.image         = m_acquiredImage;
  barrier.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseMipLevel   = 0;
  barrier.subresourceRange.levelCount     = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount     = 1;
  slot().commandBuffer->pipelineBarrier(
      vk::PipelineStageFlagBits::eTopOfPipe,
      vk::PipelineStageFlagBits::eColorAttachmentOutput,
      vk::DependencyFlagBits(0),
      nullptr,
      nullptr,
      barrier);
  m_imageLayouts[m_imageIndex] = vk::ImageLayout::eGeneral;

  vk::RenderingAttachmentInfo colorAttachment;
  colorAttachment.imageView = m_views[m_imageIndex];
  // eGeneral: acquired images are in UNDEFINED layout; dynamic rendering
  // with eGeneral needs no transition into the attachment.
  colorAttachment.imageLayout = vk::ImageLayout::eGeneral;
  colorAttachment.loadOp      = vk::AttachmentLoadOp::eClear;
  colorAttachment.storeOp     = vk::AttachmentStoreOp::eStore;
  colorAttachment.clearValue  = clearColor;

  vk::RenderingInfo renderingInfo;
  renderingInfo.renderArea.offset    = vk::Offset2D{0, 0};
  renderingInfo.renderArea.extent    = m_extent;
  renderingInfo.layerCount           = 1;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments    = &colorAttachment;

  slot().commandBuffer->beginRendering(renderingInfo);
}

void Swapchain::endRenderingAndSubmit() {
  auto& s = slot();
  s.commandBuffer->endRendering();

  // Present requires PRESENT_SRC_KHR; transition from eGeneral.
  vk::ImageMemoryBarrier barrier;
  barrier.oldLayout     = vk::ImageLayout::eGeneral;
  barrier.newLayout     = vk::ImageLayout::ePresentSrcKHR;
  barrier.srcAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;
  barrier.dstAccessMask = vk::AccessFlagBits(0);
  barrier.image         = m_acquiredImage;
  barrier.subresourceRange.aspectMask     = vk::ImageAspectFlagBits::eColor;
  barrier.subresourceRange.baseMipLevel   = 0;
  barrier.subresourceRange.levelCount     = 1;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount     = 1;
  s.commandBuffer->pipelineBarrier(
      vk::PipelineStageFlagBits::eColorAttachmentOutput,
      vk::PipelineStageFlagBits::eBottomOfPipe,
      vk::DependencyFlagBits(0),
      nullptr,
      nullptr,
      barrier);
  m_imageLayouts[m_imageIndex] = vk::ImageLayout::ePresentSrcKHR;
  s.commandBuffer->end();

  const vk::PipelineStageFlags waitStage =
      vk::PipelineStageFlagBits::eColorAttachmentOutput;
  const vk::Semaphore     imageAvailable = *s.imageAvailable;
  const vk::Semaphore     renderFinished = *s.renderFinished;
  const vk::CommandBuffer cb             = *s.commandBuffer;
  vk::SubmitInfo          submitInfo;
  submitInfo.waitSemaphoreCount   = 1;
  submitInfo.pWaitSemaphores      = &imageAvailable;
  submitInfo.pWaitDstStageMask    = &waitStage;
  submitInfo.commandBufferCount   = 1;
  submitInfo.pCommandBuffers      = &cb;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores    = &renderFinished;

  m_context->queue().submit(submitInfo, *s.fence);
}

Swapchain::Result Swapchain::present() {
  auto&                  s              = slot();
  const vk::Semaphore    renderFinished = *s.renderFinished;
  const vk::SwapchainKHR swapchain      = *m_swapchain;
  vk::PresentInfoKHR     info;
  info.waitSemaphoreCount = 1;
  info.pWaitSemaphores    = &renderFinished;
  info.swapchainCount     = 1;
  info.pSwapchains        = &swapchain;
  info.pImageIndices      = &m_imageIndex;

  const auto result = m_context->queue().presentKHR(info);
  if (result == vk::Result::eErrorOutOfDateKHR ||
      result == vk::Result::eSuboptimalKHR) {
    return Result::OutOfDate;
  }
  // The slot's renderFinished semaphore must not be re-signaled while the
  // previous present may still be consuming it. The slot fence only covers
  // the submit, so wait for the queue to drain the present here. (This
  // serializes present; revisit with present-wait once the layer settles.)
  m_context->queue().waitIdle();
  // Next acquire uses the next slot.
  m_currentSlot = (m_currentSlot + 1) % kFramesInFlight;
  return Result::Ok;
}

void Swapchain::release() {
  if (!m_swapchain) {
    return;
  }
  m_context->waitIdle();
  releaseStateSpecific();
}

void Swapchain::releaseStateSpecific() {
  m_views.clear();
  m_slots.clear();
  m_swapchain.reset();
}

}  // namespace xp::vulkan
