# core: the library with the actual code. dev (and later tests) link it.
file(GLOB_RECURSE CORE_SOURCES
    CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
)

add_library(core STATIC ${CORE_SOURCES})
project_setup_target(core)

find_package(fmt CONFIG REQUIRED)

target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/include)
target_include_directories(core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(core PUBLIC $<$<CONFIG:Debug,RelWithDebInfo>:VOXFAB_DEBUG>)

# PUBLIC: anything linking core (dev, tests) gets fmt too.
target_link_libraries(core PUBLIC
    fmt::fmt
)
