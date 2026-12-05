cmake_minimum_required(VERSION 3.15)
project(LUVsick VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Lets VS Code find all headers automatically

# Help CMake find Homebrew packages on Apple Silicon & Intel
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/usr/local")

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

add_executable(LUVsick src/main.cpp) # Replace main.cpp with your source files

target_compile_definitions(LUVsick PRIVATE GL_SILENCE_DEPRECATION)

target_link_libraries(LUVsick PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
)
