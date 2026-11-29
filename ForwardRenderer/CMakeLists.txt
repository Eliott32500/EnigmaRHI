cmake_minimum_required(VERSION 3.20)
project(VulkanForwardRenderer LANGUAGES CXX)

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.5.1)
FetchContent_Declare(stb_image GIT_REPOSITORY https://github.com/nothings/stb.git)
FetchContent_Declare(tinyobjloader GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git GIT_TAG v1.0.6)
FetchContent_MakeAvailable(glfw stb_image tinyobjloader)

file(GLOB_RECURSE FORWARD_RENDERER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Code/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Code/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Code/*.hpp"
)

add_executable(VulkanForwardRenderer ${FORWARD_RENDERER_SOURCES})

target_include_directories(VulkanForwardRenderer
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Code/include"
        "${stb_image_SOURCE_DIR}"
)

target_compile_definitions(VulkanForwardRenderer
    PRIVATE
        GLFW_INCLUDE_VULKAN
)

target_link_libraries(VulkanForwardRenderer
    PRIVATE
        Enigma::RHI
        glfw
        tinyobjloader
)

add_custom_command(TARGET VulkanForwardRenderer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets"
        "$<TARGET_FILE_DIR:VulkanForwardRenderer>/Assets"
)