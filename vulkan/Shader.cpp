#include "vulkan/Shader.h"

#include <iostream>

#include "vulkan/Context.h"
#include "sys/File.h"
#include "core/XP.h"

namespace xp::vulkan {

Shader::Shader(Context* context) : m_context(context) {}

Shader::~Shader() {
  release();
}

void Shader::init(const std::filesystem::path& path) {
  release();
  auto file = sys::File(path);
  auto code = file.read();
  XP_ASSERT(!code.empty());

  vk::ShaderModuleCreateInfo info;
  info.codeSize = static_cast<uint32_t>(code.size_bytes());
  info.pCode    = reinterpret_cast<const uint32_t*>(code.data());
  m_module.emplace(m_context->device(), info);
}

void Shader::release() {
  m_module.reset();
}

}  // namespace xp::vulkan
