cmake_minimum_required(VERSION 3.16)

# --- CMake Project Configuration ---

project(celestial_orrery LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# --- GLFW Library ---
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/glfw)

# --- GLAD Library ---
add_library(glad STATIC lib/glad/src/glad.c)
target_include_directories(glad PUBLIC lib/glad/include)

# --- GLM Library ---
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/glm/glm)

# --- PLY Reader Library ---
add_library(ply_reader STATIC lib/ply_reader/ply.cc)
target_include_directories(ply_reader PUBLIC lib/ply_reader)

# --- stb_image Library ---
add_library(stbi STATIC lib/stbi/stb_image.cpp)
target_include_directories(stbi PUBLIC lib/stbi)

# --- OpenGL ---
find_package(OpenGL REQUIRED)

# --- Application ---
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

add_executable(${PROJECT_NAME} ${SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE glad glfw glm::glm ply_reader stbi OpenGL::GL)

# --- Compiler Options ---
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)