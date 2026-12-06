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
include(cmake/Shaders.cmake)

add_subdirectory(core)
add_subdirectory(dev)

# Shaders in res/ are checked on every build, then res/ is copied next to dev
# (out/<Config>/res) so it finds files with relative paths like "res/shader.vert".
# Only changed files are copied, and only after the check, so a broken shader never lands in out/.
# dev depends on both, so building only the dev target runs them.
project_add_shader_check(shaders ${CMAKE_CURRENT_SOURCE_DIR}/res)

add_custom_target(copy_res ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/res
        $<TARGET_FILE_DIR:dev>/res
    COMMENT "Copying res to the output folder"
    VERBATIM
)
add_dependencies(copy_res shaders)
add_dependencies(dev copy_res)

# Visual Studio: F5 starts dev.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT dev)

project_write_clangd_database()
