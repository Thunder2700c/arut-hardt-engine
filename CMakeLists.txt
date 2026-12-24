cmake_minimum_required(VERSION 3.22.1)
project(openworld_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

find_package(game-activity REQUIRED CONFIG)
find_package(Vulkan REQUIRED)

FetchContent_Declare(
    VulkanMemoryAllocator
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG        v3.5.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(VulkanMemoryAllocator)

add_library(openworld_engine SHARED
    engine/platform/logger.cpp
    engine/platform/control_scheme.cpp
    engine/platform/input_router.cpp
    engine/platform/android_app.cpp

    engine/renderer/vk_allocator.cpp
    engine/renderer/vk_context.cpp
    engine/renderer/vk_swapchain.cpp
    engine/renderer/vk_shader_util.cpp
    engine/renderer/vk_pipelines.cpp
    engine/renderer/vk_debug_hud.cpp
    engine/renderer/vk_renderer.cpp

    game/camera_rig.cpp
    game/m0_scene.cpp
)

target_include_directories(openworld_engine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/engine
    ${CMAKE_CURRENT_SOURCE_DIR}/game
)

target_compile_definitions(openworld_engine PRIVATE
    VK_USE_PLATFORM_ANDROID_KHR=1
    VMA_STATIC_VULKAN_FUNCTIONS=0
    VMA_DYNAMIC_VULKAN_FUNCTIONS=1
)

target_compile_options(openworld_engine PRIVATE
    -Wall
    -Wextra
    -Werror=return-type
    -Wno-missing-field-initializers
)

target_link_libraries(openworld_engine PRIVATE
    game-activity::game-activity_static
    GPUOpen::VulkanMemoryAllocator
    Vulkan::Vulkan
    android
    log
)

# Guarantee android_main entry point stays exported with GameActivity static glue.
target_link_options(openworld_engine PRIVATE
    "-u" "Java_com_google_androidgamesdk_GameActivity_initializeNativeCode"
    "-Wl,-z,max-page-size=16384"
)
