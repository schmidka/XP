find_package(Vulkan 1.3 REQUIRED COMPONENTS glslc)

# xp::core: the Vulkan/GLFW/ImGui layer, independent of any application.
add_library(xp_core STATIC
  vulkan/Context.cpp
  vulkan/Swapchain.cpp
  vulkan/Image.cpp
  vulkan/Shader.cpp
  vulkan/ComputePipeline.cpp

  imgui/imgui_impl_glfw.cpp
  imgui/imgui_impl_vulkan.cpp

  sys/File.cpp
  $<$<BOOL:${WIN32}>:sys/PathsWindows.cpp>
  $<$<NOT:$<BOOL:${WIN32}>>:sys/PathsPosix.cpp>
  sys/Spinlock.cpp
  sys/RWSpinlock.cpp
  sys/ThreadPool.cpp
  sys/Window.cpp

  core/NVSet.cpp
  core/RNG.cpp
)

add_library(xp::core ALIAS xp_core)

target_include_directories(xp_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(xp_core PUBLIC cxx_std_20)
target_compile_definitions(xp_core PUBLIC
  VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS)
target_link_libraries(xp_core
  PUBLIC glfw imgui Vulkan::Vulkan)
set_target_properties(xp_core PROPERTIES FOLDER "xp")

if (MSVC)
  target_compile_options(xp_core PRIVATE
    /W4
    /experimental:external
    /external:anglebrackets
    /external:W1)
endif()

# Match the folder structure in the MSVC solution
set(headers
  imgui/imgui_impl_glfw.h
  imgui/imgui_impl_vulkan.h
  core/XP.h
  core/NVSet.h
  core/RNG.h
  sys/File.h
  sys/Paths.h
  sys/Spinlock.h
  sys/RWSpinlock.h
  sys/ThreadPool.h
  sys/Window.h
  vulkan/Context.h
  vulkan/Swapchain.h
  vulkan/Image.h
  vulkan/Shader.h
  vulkan/ComputePipeline.h
)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} PREFIX "Headers" FILES ${headers})
