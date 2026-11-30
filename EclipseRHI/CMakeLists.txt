cmake_minimum_required(VERSION 3.20)
project(EclipseRHI LANGUAGES CXX)

include(FetchContent)

# ---- Dépendances de la RHI ----
find_package(Vulkan REQUIRED)

FetchContent_Declare(volk GIT_REPOSITORY https://github.com/zeux/volk.git GIT_TAG 1.4.350)
FetchContent_Declare(vma  GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator GIT_TAG v3.5.0)
FetchContent_MakeAvailable(volk vma)

target_compile_definitions(volk PUBLIC VK_USE_PLATFORM_WIN32_KHR)

# ---- Bibliothèque ----
file(GLOB_RECURSE RHI_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/backends/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Logger/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Logger/*.cpp"
)

add_library(EnigmaRHI STATIC ${RHI_SOURCES})
add_library(Enigma::RHI ALIAS EnigmaRHI)

target_compile_features(EnigmaRHI PUBLIC cxx_std_20)

target_include_directories(EnigmaRHI
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/Logger/include"
)

target_include_directories(EnigmaRHI
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/backends"
)

target_compile_definitions(EnigmaRHI
    PUBLIC
        VK_NO_PROTOTYPES
        VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)

target_link_libraries(EnigmaRHI
    PUBLIC
        Vulkan::Headers
        volk
    PRIVATE
        VulkanMemoryAllocator
)