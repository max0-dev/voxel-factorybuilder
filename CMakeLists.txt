cmake_minimum_required(VERSION 3.31)

# vcpkg comes from the submodule unless a toolchain was passed in (-DCMAKE_TOOLCHAIN_FILE=...).
# It bootstraps itself and installs vcpkg.json's dependencies on the first configure.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

project(template VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Ninja/Makefiles write compile_commands.json themselves; for Visual Studio see cmake/ClangdDatabase.cmake.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Put ALL_BUILD / ZERO_CHECK in a "CMakePredefinedTargets" folder in Solution Explorer.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(cmake/ClangdDatabase.cmake)

find_package(fmt CONFIG REQUIRED)

# Multi-config generators append /<Config> to these, e.g. out/Debug.
function(set_output_dirs target)
    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out
    )
endfunction()

add_executable(template main.cpp)
target_link_libraries(template PRIVATE fmt::fmt)
set_output_dirs(template)
project_add_clangd_target(template)

# Visual Studio: F5 starts the template.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT template)

project_write_clangd_database()
