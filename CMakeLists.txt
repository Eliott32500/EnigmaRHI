cmake_minimum_required(VERSION 3.20)
project(EnigmaRHI_Workspace LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(EclipseRHI)
add_subdirectory(ForwardRenderer)