#pragma once

// Includes
#include <filesystem>
#include <optional>
#include <vulkan/vulkan_raii.hpp>

#include "core/XP.h"

namespace xp::vulkan {

///////////////////////
// Forward declarations
class Context;

/////////
// Shader
//
// Shader module loaded from an on-disk SPV bytecode file.
class Shader {
public:
  explicit Shader(Context* context);
  ~Shader();

  // Disallow copying or moving
  XP_NO_COPY(Shader)
  XP_NO_MOVE(Shader)

  // Load the shader module.
  void init(const std::filesystem::path& path);
  // Release the shader module.
  void release();

  vk::ShaderModule module() const { return *m_module; }
  bool             isValid() const { return m_module.has_value(); }

private:
  Context*                              m_context;
  std::optional<vk::raii::ShaderModule> m_module;
};

}  // namespace xp::vulkan
