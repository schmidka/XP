#pragma once

// Includes
#include <optional>
#include <span>
#include <vulkan/vulkan_raii.hpp>

#include "core/XP.h"

namespace xp::vulkan {

///////////////////////
// Forward declarations
class Context;
class Shader;

//////////////////
// ComputePipeline
//
// Abstract an image-generating compute shader.
class ComputePipeline {
public:
  explicit ComputePipeline(Context* context);
  ~ComputePipeline();

  // Disallow copying or moving
  XP_NO_COPY(ComputePipeline)
  XP_NO_MOVE(ComputePipeline)

  // Initialize the pipeline with layouts for push constants and descriptors.
  void init(Shader*                            shader,
            std::span<vk::PushConstantRange>   ranges,
            std::span<vk::DescriptorSetLayout> layouts);

  // Set the extent dispatched to.
  void createOrResize(uint32_t width, uint32_t height);

  // Bind the pipeline as active.
  void bind(const vk::raii::CommandBuffer& buffer) const;
  // Dispatch the pipeline.
  void compute(const vk::raii::CommandBuffer& buffer) const;
  // Release all held vulkan resources.
  void release();

  vk::PipelineLayout pipelineLayout() const { return *m_layout; }

private:
  Context* m_context;

  std::optional<vk::raii::PipelineLayout> m_layout;
  std::optional<vk::raii::Pipeline>       m_pipeline;
  vk::Extent2D                            m_extent = {0, 0};
};

}  // namespace xp::vulkan
