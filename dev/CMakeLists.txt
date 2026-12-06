# dev: the executable. Keep it thin; logic belongs in core where tests can reach it.
file(GLOB_RECURSE DEV_SOURCES
    CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
)

add_executable(dev ${DEV_SOURCES})
project_setup_target(dev)

find_package(imgui CONFIG REQUIRED)

target_include_directories(dev PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/include)

# fmt comes through core (PUBLIC there).
target_link_libraries(dev PRIVATE
    core
    imgui::imgui
)

# Visual Studio: run/debug from the output folder (out/<Config>), so files next to the exe are found.
# VS Code's "CMake: Debug" can't use this (the file API leaves the genex unevaluated); .vscode/settings.json
# sets cmake.debugConfig.cwd instead.
set_target_properties(dev PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:dev>")
