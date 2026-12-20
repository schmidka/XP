#pragma once

// Includes
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

#include "vulkan/Swapchain.h"
#include "core/XP.h"

/////////////////////////
// Forward declarations
struct GLFWwindow;

namespace xp::vulkan {
class Context;
}  // namespace xp::vulkan

namespace xp::sys {

////////////////
// Window
//
// GLFW window with an ImGui UI, driving a xp::vulkan::Swapchain. Knows
// nothing about renderers or application state; the application drives
// the frame loop and listens for resizes.
class Window {
public:
  using ResizeListener =
      std::function<void(vk::Extent2D extent, vk::Format format)>;

  Window(xp::vulkan::Context* context,
         std::string          title,
         uint32_t             width,
         uint32_t             height);
  ~Window();

  // Disallow copying or moving
  XP_NO_COPY(Window)
  XP_NO_MOVE(Window)

  // Instance extensions GLFW requires for a Vulkan surface.
  static std::vector<std::string> getRequiredInstanceExtensions();

  bool isValid() const { return m_window != nullptr; }
  bool shouldClose() const;

  // Poll events and handle any resize, then start an ImGui frame and
  // begin rendering on the acquired swapchain image. Returns false when
  // the window is closed, minimized, or the swapchain is out of date.
  bool beginFrame();

  // Render the ImGui draw data, end rendering, submit, and present.
  void endFrame();

  const vk::raii::CommandBuffer& commandBuffer() const {
    return m_swapchain.commandBuffer();
  }
  vk::Extent2D extent() const { return m_swapchain.extent(); }
  vk::Format   format() const { return m_swapchain.format(); }

  // Register a listener notified on resize (and once on the first frame
  // with the initial extent). Listeners are non-owning callbacks.
  void addResizeListener(ResizeListener listener) {
    m_resizeListeners.push_back(std::move(listener));
  }

  // Release the window, swapchain, and ImGui state.
  void release();

private:
  xp::vulkan::Context*                m_context;
  xp::vulkan::Swapchain               m_swapchain;
  std::optional<vk::raii::SurfaceKHR> m_surface;
  std::vector<ResizeListener>         m_resizeListeners;

  GLFWwindow* m_window               = nullptr;
  bool        m_resizePending        = false;
  bool        m_initialResizePending = false;

  // Notify all resize listeners with the current extent and format.
  void notifyResize();
};

}  // namespace xp::sys
