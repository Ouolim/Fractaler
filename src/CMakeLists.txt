cmake_minimum_required(VERSION 3.16)
project(Fractaler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)

add_subdirectory(SDL)

add_executable(Fractaler main.cpp)
target_link_libraries(Fractaler PRIVATE SDL3::SDL3)