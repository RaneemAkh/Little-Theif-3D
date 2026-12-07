# Configures the Little Thief 3D build and links OpenGL, audio, and asset dependencies.
cmake_minimum_required(VERSION 3.20)
project(LittleThief3D VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(GLUT REQUIRED)
find_path(DEVIL_INCLUDE_DIR NAMES IL/il.h REQUIRED)
find_library(DEVIL_LIBRARY NAMES DevIL IL REQUIRED)

add_executable(LittleThief3D
    src/main.cpp
    src/Game.cpp
    src/Renderer.cpp
    src/Audio.cpp
)

target_include_directories(LittleThief3D PRIVATE ${DEVIL_INCLUDE_DIR})
target_link_libraries(LittleThief3D PRIVATE
    OpenGL::GL
    GLEW::GLEW
    GLUT::GLUT
    ${DEVIL_LIBRARY}
)

if(TARGET OpenGL::GLU)
    target_link_libraries(LittleThief3D PRIVATE OpenGL::GLU)
elseif(WIN32)
    target_link_libraries(LittleThief3D PRIVATE glu32)
else()
    find_library(GLU_LIBRARY NAMES GLU REQUIRED)
    target_link_libraries(LittleThief3D PRIVATE ${GLU_LIBRARY})
endif()

if(WIN32)
    target_link_libraries(LittleThief3D PRIVATE winmm)
    target_compile_definitions(LittleThief3D PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    # vcpkg's default x64-windows triplet uses DLLs. Copy them beside the executable
    # so Windows can load DevIL / GLEW / FreeGLUT when launched from VS Code.
    if(DEFINED VCPKG_TARGET_TRIPLET)
        set(VCPKG_BIN_DIR "${CMAKE_BINARY_DIR}/vcpkg_installed/${VCPKG_TARGET_TRIPLET}/bin")
        if(EXISTS "${VCPKG_BIN_DIR}")
            add_custom_command(TARGET LittleThief3D POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${VCPKG_BIN_DIR}" "$<TARGET_FILE_DIR:LittleThief3D>"
            )
        endif()
    endif()
endif()

if(MSVC)
    target_compile_options(LittleThief3D PRIVATE /W4 /permissive-)
else()
    target_compile_options(LittleThief3D PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Make the relative assets path work when launching the executable from build/.
file(COPY ${CMAKE_SOURCE_DIR}/assets DESTINATION ${CMAKE_BINARY_DIR})
