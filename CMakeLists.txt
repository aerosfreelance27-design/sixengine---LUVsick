cmake_minimum_required(VERSION 3.22)
project(LUVsick)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

# Define ImGui source files
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Create executable
add_executable(${PROJECT_NAME}
 src/main.cpp 
 src/loop.cpp 
 src/camera_controller.cpp
 src/camera_controller.h
 src/inputSystem.hpp
 src/input.hpp
 src/inputActions.hpp
 src/events.hpp
 src/engine.h
 src/editorTheme.hpp
 src/viewport.cpp
 ${IMGUI_SOURCES}
 src/viewport.h
 src/shader.h)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "Build Assimp tests")
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "Build Assimp tools")
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "Build Assimp samples")
set(ASSIMP_INSTALL OFF CACHE BOOL "Install Assimp")
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "Treat Assimp warnings as errors" FORCE)
add_subdirectory(external/assimp EXCLUDE_FROM_ALL)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(LUVsick PRIVATE
    GLEW::GLEW
    glfw
    assimp::assimp
    "-framework OpenGL"
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
)


