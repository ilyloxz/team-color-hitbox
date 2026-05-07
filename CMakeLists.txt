cmake_minimum_required(VERSION 3.10)
project(TeamColorHitbox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build as a shared library (DLL)
add_library(TeamColorHitbox SHARED
    src/dllmain.cpp
    src/jvm.cpp
    src/minecraft.cpp
    src/renderer.cpp
    src/hooks.cpp
)

target_include_directories(TeamColorHitbox PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(TeamColorHitbox PRIVATE
    opengl32
    gdi32
)

# Output the DLL with a clean name
set_target_properties(TeamColorHitbox PROPERTIES
    PREFIX ""
    OUTPUT_NAME "TeamColorHitbox"
)
