cmake_minimum_required(VERSION 3.16)
project(Fractaler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
#set(CMAKE_CXX_FLAGS "-O3 -Wall -Wextra -fsanitize=address,undefined")
set(CMAKE_CXX_FLAGS "-O3 -Wall -Wextra ")

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)

add_subdirectory(SDL)

add_executable(Fractaler main.cpp
        src/worker.cpp
        src/job.cpp
        src/SDLInterface.cpp
        src/frameContainer.cpp
        src/imageSerializer.cpp
        src/layers.cpp
        src/coloring.cpp
)

target_link_libraries(Fractaler PRIVATE SDL3::SDL3)
#target_link_libraries(Fractaler SDL3::SDL3)