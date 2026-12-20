# xp

A C++20 utility library, built as the `xp::core` static library target.
It is organized into three module namespaces:

| Namespace | Folder | Contents |
| --- | --- | --- |
| `xp::core` | `core/` | Common macros (`XP.h`): asserts, `XP_UNUSED`, and the `XP_NO_COPY`/`XP_NO_MOVE`/`XP_DEFAULT_*`/`XP_CUSTOM_*` copy/move family. `NVSet` (ordered name-value configuration sets) and `RNG` (pcg-based random number generator). |
| `xp::sys` | `sys/` | Operating-system abstractions: `Window` (GLFW window + ImGui UI, driving an `xp::vulkan::Swapchain`), `File` (lazy file loader), `ThreadPool`, and `Spinlock`/`RWSpinlock`. |
| `xp::vulkan` | `vulkan/` | Vulkan-HPP (`vk::raii`) resources: `Context` (instance, device, single queue), `Swapchain` (dynamic rendering, two frames in flight), `Image`, `Shader`, and `ComputePipeline`. |

The `imgui/` folder holds the ImGui GLFW/Vulkan backends used by `sys/Window`.

## Requirements

- C++20 and a Vulkan 1.3 SDK with Vulkan-HPP.
- Dynamic rendering is required; `xp::vulkan::Context` fails loudly on
  devices without it. RAII constructors throw on error.
- `VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS` is defined by the
  library target.

## Building

```cmake
add_subdirectory(xp)
```

Consuming code includes headers as `"vulkan/Context.h"`, `"sys/Window.h"`,
`"core/XP.h"`, and so on, and links against `xp::core`.
