cmake_minimum_required(VERSION 3.22)
project(LUVsick)
enable_language(OBJCXX)
include(CTest)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OBJCXX_STANDARD 23)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(Python3 3.9 REQUIRED COMPONENTS Development.Embed)
find_program(DOTNET_EXECUTABLE dotnet REQUIRED)

get_filename_component(DOTNET_EXECUTABLE_REAL "${DOTNET_EXECUTABLE}" REALPATH)
get_filename_component(DOTNET_ROOT "${DOTNET_EXECUTABLE_REAL}" DIRECTORY)
set(DOTNET_HOSTFXR_MAJOR_VERSION 10)
if(CMAKE_OSX_ARCHITECTURES MATCHES "arm64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(DOTNET_RUNTIME_ARCH arm64)
else()
    set(DOTNET_RUNTIME_ARCH x64)
endif()

file(GLOB DOTNET_HOSTFXR_LIBRARIES
    "${DOTNET_ROOT}/host/fxr/${DOTNET_HOSTFXR_MAJOR_VERSION}.0.*/libhostfxr.dylib")
list(SORT DOTNET_HOSTFXR_LIBRARIES COMPARE NATURAL ORDER DESCENDING)
if(NOT DOTNET_HOSTFXR_LIBRARIES)
    message(FATAL_ERROR "Could not find libhostfxr.dylib under ${DOTNET_ROOT}/host/fxr")
endif()
list(GET DOTNET_HOSTFXR_LIBRARIES 0 DOTNET_HOSTFXR_LIBRARY)
get_filename_component(DOTNET_HOSTFXR_VERSION_DIR "${DOTNET_HOSTFXR_LIBRARY}" DIRECTORY)
get_filename_component(DOTNET_HOSTFXR_VERSION "${DOTNET_HOSTFXR_VERSION_DIR}" NAME)
set(DOTNET_HOSTING_INCLUDE_DIR
    "${DOTNET_ROOT}/packs/Microsoft.NETCore.App.Host.osx-${DOTNET_RUNTIME_ARCH}/${DOTNET_HOSTFXR_VERSION}/runtimes/osx-${DOTNET_RUNTIME_ARCH}/native")
if(NOT EXISTS "${DOTNET_HOSTING_INCLUDE_DIR}/hostfxr.h")
    message(FATAL_ERROR "Could not find .NET hosting headers in ${DOTNET_HOSTING_INCLUDE_DIR}")
endif()

set(MANAGED_SCRIPT_HOST_PROJECT "${CMAKE_CURRENT_SOURCE_DIR}/scripts/managed/ScriptHost.csproj")
set(MANAGED_SCRIPT_HOST_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/managed")
set(MANAGED_SCRIPT_HOST_DLL "${MANAGED_SCRIPT_HOST_OUTPUT_DIR}/Luvsick.ScriptHost.dll")
set(MANAGED_SCRIPT_HOST_RUNTIME_CONFIG "${MANAGED_SCRIPT_HOST_OUTPUT_DIR}/Luvsick.ScriptHost.runtimeconfig.json")
set(MANAGED_SCRIPT_HOST_DEPS "${MANAGED_SCRIPT_HOST_OUTPUT_DIR}/Luvsick.ScriptHost.deps.json")
add_custom_command(
    OUTPUT
        "${MANAGED_SCRIPT_HOST_DLL}"
        "${MANAGED_SCRIPT_HOST_RUNTIME_CONFIG}"
        "${MANAGED_SCRIPT_HOST_DEPS}"
    COMMAND "${DOTNET_EXECUTABLE}" build "${MANAGED_SCRIPT_HOST_PROJECT}"
        --configuration Release
        --output "${MANAGED_SCRIPT_HOST_OUTPUT_DIR}"
        --nologo
    DEPENDS
        "${MANAGED_SCRIPT_HOST_PROJECT}"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/managed/ScriptHost.cs"
    VERBATIM
    COMMENT "Building the embedded .NET scripting host")
add_custom_target(LuvsickManagedScriptHost
    DEPENDS
        "${MANAGED_SCRIPT_HOST_DLL}"
        "${MANAGED_SCRIPT_HOST_RUNTIME_CONFIG}"
        "${MANAGED_SCRIPT_HOST_DEPS}")
set(MANAGED_SCRIPT_EXAMPLE_PROJECT
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/examples/csharp/ExampleScript.csproj")
set(MANAGED_SCRIPT_EXAMPLE_DLL
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/examples/csharp/bin/Release/net10.0/ExampleScript.dll")
add_custom_command(
    OUTPUT "${MANAGED_SCRIPT_EXAMPLE_DLL}"
    COMMAND "${DOTNET_EXECUTABLE}" build "${MANAGED_SCRIPT_EXAMPLE_PROJECT}"
        --configuration Release
        --nologo
    DEPENDS
        "${MANAGED_SCRIPT_EXAMPLE_PROJECT}"
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/examples/csharp/ExampleScript.cs"
        "${MANAGED_SCRIPT_HOST_DLL}"
    VERBATIM
    COMMENT "Building the C# scripting example")
add_custom_target(LuvsickExampleCSharpScript DEPENDS "${MANAGED_SCRIPT_EXAMPLE_DLL}")
add_dependencies(LuvsickExampleCSharpScript LuvsickManagedScriptHost)

# Define ImGui source files
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)
set(IMGUI_FILE_DIALOG_DIR ${CMAKE_SOURCE_DIR}/external/ImGuiFileDialog)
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
 src/audio_player.h
 src/audio_player.mm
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
 ${IMGUI_FILE_DIALOG_DIR}/ImGuiFileDialog.cpp
 src/viewport.h
 src/shader.h
 src/mesh.h
 src/mesh.cpp
 src/model.cpp
 src/keybinds.cpp
 src/keybinds.h
 src/scripting.h
 src/scripting.cpp)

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
    ${IMGUI_FILE_DIALOG_DIR}
    ${CMAKE_SOURCE_DIR}/external/assimp/contrib/stb
    ${CMAKE_SOURCE_DIR}/external/audio/include
    "${DOTNET_HOSTING_INCLUDE_DIR}"
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    IMGUI_DEFINE_MATH_OPERATORS
    "LUVSICK_STARTUP_AUDIO_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/external/audio/include/LUVsick!.wav\""
    "LUVSICK_DOTNET_EXECUTABLE=\"${DOTNET_EXECUTABLE}\""
    "LUVSICK_HOSTFXR_PATH=\"${DOTNET_HOSTFXR_LIBRARY}\""
    "LUVSICK_SCRIPT_HOST_DLL=\"${MANAGED_SCRIPT_HOST_DLL}\""
    "LUVSICK_SCRIPT_HOST_RUNTIME_CONFIG=\"${MANAGED_SCRIPT_HOST_RUNTIME_CONFIG}\""
)

target_link_libraries(LUVsick PRIVATE
    GLEW::GLEW
    glfw
    Python3::Python
    assimp::assimp
    ${CMAKE_DL_LIBS}
    "-framework OpenGL"
    "-framework Cocoa"
    "-framework AVFoundation"
    "-framework IOKit"
    "-framework CoreVideo"
)

add_dependencies(${PROJECT_NAME} LuvsickManagedScriptHost)

if(BUILD_TESTING)
    add_executable(scripting_runtime_test
        tests/scripting_runtime_test.cpp
        src/scripting.cpp)
    target_include_directories(scripting_runtime_test PRIVATE
        src
        "${DOTNET_HOSTING_INCLUDE_DIR}")
    target_compile_definitions(scripting_runtime_test PRIVATE
        "LUVSICK_DOTNET_EXECUTABLE=\"${DOTNET_EXECUTABLE}\""
        "LUVSICK_HOSTFXR_PATH=\"${DOTNET_HOSTFXR_LIBRARY}\""
        "LUVSICK_SCRIPT_HOST_DLL=\"${MANAGED_SCRIPT_HOST_DLL}\""
        "LUVSICK_SCRIPT_HOST_RUNTIME_CONFIG=\"${MANAGED_SCRIPT_HOST_RUNTIME_CONFIG}\""
        "SCRIPTING_PYTHON_TEST_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/scripts/examples/python/move_first_entity.py\""
        "SCRIPTING_CSHARP_TEST_PATH=\"${MANAGED_SCRIPT_EXAMPLE_DLL}\"")
    target_link_libraries(scripting_runtime_test PRIVATE Python3::Python ${CMAKE_DL_LIBS})
    add_dependencies(scripting_runtime_test LuvsickExampleCSharpScript)
    add_test(NAME embedded_scripting_runtime COMMAND scripting_runtime_test)
endif()


