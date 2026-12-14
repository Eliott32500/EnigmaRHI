cmake_minimum_required(VERSION 3.21)

project(EnigmaRHI_Workspace LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)

add_subdirectory(EclipseRHI)
add_subdirectory(ForwardRenderer)
