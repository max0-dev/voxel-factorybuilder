cmake_minimum_required(VERSION 3.31)

# vcpkg comes from the submodule unless a toolchain was passed in (-DCMAKE_TOOLCHAIN_FILE=...).
# It bootstraps itself and installs vcpkg.json's dependencies on the first configure.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

project(voxfab VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Ninja/Makefiles write compile_commands.json themselves; for Visual Studio see cmake/ClangdDatabase.cmake.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Put ALL_BUILD / ZERO_CHECK in a "CMakePredefinedTargets" folder in Solution Explorer.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(ENABLE_SANITIZERS "Build the Debug config with AddressSanitizer" OFF)
option(WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/ProjectOptions.cmake)
include(cmake/ClangdDatabase.cmake)

add_subdirectory(core)
add_subdirectory(dev)

# Visual Studio: F5 starts dev.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT dev)

project_write_clangd_database()
