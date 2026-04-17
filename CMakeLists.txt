cmake_minimum_required(VERSION 3.10)
project(chip8-8-emu C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(SOURCES
    src/pc/main.c
    src/core/chip8.c
    src/pc/platform.c
    src/core/stack.c
    src/utils.c
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE include)

find_package(raylib QUIET)

if (NOT raylib_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_search_module(RAYLIB REQUIRED raylib)
    target_include_directories(${PROJECT_NAME} PRIVATE ${RAYLIB_INCLUDE_DIRS})
    target_link_directories(${PROJECT_NAME} PRIVATE ${RAYLIB_LIBRARY_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${RAYLIB_LIBRARIES} m)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE raylib m)
endif()
