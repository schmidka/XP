#include "vulkan/ComputePipeline.h"

#include <iostream>

#include "vulkan/Context.h"
#include "vulkan/Shader.h"

namespace xp::vulkan {

ComputePipeline::ComputePipeline(Context* context) : m_context(context) {}

ComputePipeline::~ComputePipeline() {
  release();
}

void ComputePipeline::init(Shader*                            shader,
                           std::span<vk::PushConstantRange>   ranges,
                           std::span<vk::DescriptorSetLayout> layouts) {
  release();

  vk::PipelineShaderStageCreateInfo stage;
  stage.stage  = vk::ShaderStageFlagBits::eCompute;
  stage.module = shader->module();
  stage.pName  = "main";

  vk::PipelineLayoutCreateInfo layoutInfo;
  layoutInfo.setLayoutCount         = static_cast<uint32_t>(layouts.size());
  layoutInfo.pSetLayouts            = layouts.data();
  layoutInfo.pushConstantRangeCount = static_cast<uint32_t>(ranges.size());
  layoutInfo.pPushConstantRanges    = ranges.data();
  m_layout.emplace(m_context->device(), layoutInfo);

  vk::ComputePipelineCreateInfo pipelineInfo;
  pipelineInfo.stage  = stage;
  pipelineInfo.layout = *m_layout;
  m_pipeline = m_context->device().createComputePipeline(nullptr, pipelineInfo);
}

void ComputePipeline::createOrResize(uint32_t width, uint32_t height) {
  m_extent = vk::Extent2D{width, height};
}

void ComputePipeline::bind(const vk::raii::CommandBuffer& buffer) const {
  buffer.bindPipeline(vk::PipelineBindPoint::eCompute, *m_pipeline);
}

void ComputePipeline::compute(const vk::raii::CommandBuffer& buffer) const {
  // TODO(karl): read workgroup layout data from shader? Write to shader?
  // Mutual hardcoding is bad.
  constexpr vk::Extent2D SIZE  = {8, 8};
  const uint32_t         width = (m_extent.width + SIZE.width - 1) / SIZE.width;
  const uint32_t height = (m_extent.height + SIZE.height - 1) / SIZE.height;
  buffer.dispatch(width, height, 1);
}

void ComputePipeline::release() {
  if (m_pipeline) {
    m_context->waitIdle();
    m_pipeline.reset();
    m_layout.reset();
  }
}

}  // namespace xp::vulkan
