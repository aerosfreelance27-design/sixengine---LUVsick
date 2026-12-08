#include "engine.h"
#include "audio_player.h"
#include "camera_controller.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui_internal.h"
#include "shader.h"
#include "viewport.h"
#include "ImGuiFileDialog.h"
#include "model.h"
#include "keybinds.h"
#include "scripting.h"

#include <memory>
#include <vector>
#include <string>
#include <array>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cerrno>
#include <fstream>
#include <filesystem>
#include <iterator>
#include <limits>
#include <cmath>
#include <algorithm>
#include <utility>
#include <system_error>
#include <spawn.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

extern char** environ;

struct SceneEntity {
    std::string name;
    std::unique_ptr<Model> model;
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 rotation = glm::vec3(0.0f);
    glm::vec3 scale    = glm::vec3(1.0f);

    std::array<float, 16> GetModelMatrix() const {
        glm::mat4 mat = glm::mat4(1.0f);
        mat = glm::translate(mat, position);
        mat = glm::rotate(mat, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        mat = glm::scale(mat, scale);

        std::array<float, 16> out;
        std::memcpy(out.data(), glm::value_ptr(mat), 16 * sizeof(float));
        return out;
    }

    std::pair<glm::vec3, float> GetFocusTargetAndDistance() const {
        if (!model) {
            return {position, 3.0f};
        }

        glm::vec3 bounds_min(std::numeric_limits<float>::max());
        glm::vec3 bounds_max(std::numeric_limits<float>::lowest());
        bool has_vertices = false;

        for (const Mesh& mesh : model->meshes) {
            for (const Vertex& vertex : mesh.vertices) {
                bounds_min = glm::min(bounds_min, vertex.Position);
                bounds_max = glm::max(bounds_max, vertex.Position);
                has_vertices = true;
            }
        }

        if (!has_vertices) {
            return {position, 3.0f};
        }

        const glm::vec3 local_center = (bounds_min + bounds_max) * 0.5f;
        const auto model_matrix_data = GetModelMatrix();
        const glm::mat4 model_matrix = glm::make_mat4(model_matrix_data.data());
        const glm::vec3 world_center = glm::vec3(model_matrix * glm::vec4(local_center, 1.0f));
        const glm::vec3 scaled_size = (bounds_max - bounds_min) * glm::abs(scale);
        const float radius = glm::length(scaled_size) * 0.5f;
        const float distance = std::max(radius / std::sin(glm::radians(22.5f)) * 1.15f, 1.0f);
        return {world_center, distance};
    }
};

void loop() {
    double start_time = glfwGetTime();
    double last_time = start_time;

    Viewport main_viewport("Viewport");
    CameraController camera;
    ScriptingRuntime scripting_runtime;
    Shader model_shader("src/model.vert", "src/model.frag");

    std::vector<SceneEntity> scene_entities;
    int selected_entity_idx = -1;
    std::vector<std::string> engine_logs = { "LUVsick Engine initialized." };
    bool project_active = false;
    std::filesystem::path active_project_root;
    std::filesystem::path active_assets_root;
    std::filesystem::path current_content_directory;
    std::filesystem::path code_editor_path;
    std::vector<char> code_editor_buffer(1024 * 1024, '\0');
    std::string code_editor_error;
    const auto reset_code_editor = [&] {
        static constexpr char starter_source[] =
            "import engine\n\n"
            "engine.log(\"Hello from LUVsick\")\n";
        std::fill(code_editor_buffer.begin(), code_editor_buffer.end(), '\0');
        std::copy(std::begin(starter_source), std::end(starter_source), code_editor_buffer.begin());
        code_editor_path.clear();
        code_editor_error.clear();
    };
    reset_code_editor();
    char project_name[128] = "New Project";
    char new_folder_name[128]{};
    std::error_code startup_path_error;
    std::filesystem::path project_parent_directory = std::filesystem::current_path(startup_path_error);
    std::string project_creation_error;
    std::string asset_folder_error;
    if (startup_path_error) {
        project_creation_error = "Could not determine the initial project location: " + startup_path_error.message();
    }

    const auto open_model_picker = [] {
        IGFD::FileDialogConfig config;
        config.path = ".";
        config.flags = ImGuiFileDialogFlags_Modal | ImGuiFileDialogFlags_ShowDevicesButton;
        ImGuiFileDialog::Instance()->openDialog(
            "ImportModelDlg",
            "Import 3D Model",
            "3D Models{.obj,.fbx,.gltf,.glb,.dae,.blend},All Files{.*}",
            config
        );
    };
    const auto open_script_picker = [&] {
        IGFD::FileDialogConfig config;
        config.path = current_content_directory.empty() ? "." : current_content_directory.string();
        config.flags = ImGuiFileDialogFlags_Modal | ImGuiFileDialogFlags_ShowDevicesButton;
        ImGuiFileDialog::Instance()->openDialog(
            "RunScriptDlg",
            "Run Script",
            "Scripts{.py,.dll}",
            config
        );
    };
    const auto open_code_picker = [&] {
        IGFD::FileDialogConfig config;
        config.path = code_editor_path.empty()
            ? (current_content_directory.empty() ? "." : current_content_directory.string())
            : code_editor_path.parent_path().string();
        config.fileName = code_editor_path.filename().string();
        config.flags = ImGuiFileDialogFlags_Modal | ImGuiFileDialogFlags_ShowDevicesButton;
        ImGuiFileDialog::Instance()->openDialog(
            "OpenCodeDlg",
            "Open Script Source",
            "Code{.py,.cs}",
            config
        );
    };
    const auto open_code_save_picker = [&] {
        IGFD::FileDialogConfig config;
        config.path = code_editor_path.empty()
            ? (current_content_directory.empty() ? "." : current_content_directory.string())
            : code_editor_path.parent_path().string();
        config.fileName = code_editor_path.empty() ? "NewScript.py" : code_editor_path.filename().string();
        config.flags = ImGuiFileDialogFlags_Modal | ImGuiFileDialogFlags_ShowDevicesButton |
            ImGuiFileDialogFlags_ConfirmOverwrite;
        ImGuiFileDialog::Instance()->openDialog(
            "SaveCodeDlg",
            "Save Script Source",
            "Python{.py},CSharp{.cs}",
            config
        );
    };
    const auto load_code_file = [&](const std::filesystem::path& path) {
        std::error_code file_error;
        const auto size = std::filesystem::file_size(path, file_error);
        if (file_error) {
            code_editor_error = "Could not inspect script: " + file_error.message();
            return false;
        }
        if (size >= code_editor_buffer.size()) {
            code_editor_error = "Script is larger than the 1 MiB editor limit.";
            return false;
        }

        std::ifstream file(path, std::ios::binary);
        if (!file) {
            code_editor_error = "Could not open script: " + path.string();
            return false;
        }
        std::string contents{
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()};
        if (!file && !file.eof()) {
            code_editor_error = "Could not read script: " + path.string();
            return false;
        }
        if (contents.size() >= code_editor_buffer.size()) {
            code_editor_error = "Script is larger than the 1 MiB editor limit.";
            return false;
        }
        std::fill(code_editor_buffer.begin(), code_editor_buffer.end(), '\0');
        std::copy(contents.begin(), contents.end(), code_editor_buffer.begin());
        code_editor_path = path;
        code_editor_error.clear();
        return true;
    };
    const auto save_code_file = [&](const std::filesystem::path& path) {
        std::string extension = path.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        if (extension != ".py" && extension != ".cs") {
            code_editor_error = "Script source must use a .py or .cs extension.";
            return false;
        }

        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file) {
            code_editor_error = "Could not save script: " + path.string();
            return false;
        }
        const std::size_t source_size = std::strlen(code_editor_buffer.data());
        file.write(code_editor_buffer.data(), static_cast<std::streamsize>(source_size));
        if (!file) {
            code_editor_error = "Could not finish saving script: " + path.string();
            return false;
        }
        code_editor_path = path;
        code_editor_error.clear();
        return true;
    };
    const auto open_project_location_picker = [&] {
        IGFD::FileDialogConfig config;
        config.path = project_parent_directory.empty() ? "." : project_parent_directory.string();
        config.flags = ImGuiFileDialogFlags_Modal | ImGuiFileDialogFlags_ShowDevicesButton;
        ImGuiFileDialog::Instance()->openDialog(
            "ProjectLocationDlg",
            "Choose Project Location",
            nullptr,
            config
        );
    };
    const auto display_themed_file_dialog = [](
        const std::string& key,
        ImGuiWindowFlags flags,
        const ImVec2& min_size) {
        const ImVec4 forest(0.20f, 0.24f, 0.19f, 1.0f);
        const ImVec4 moss(0.30f, 0.35f, 0.27f, 1.0f);
        const ImVec4 olive(0.40f, 0.44f, 0.33f, 1.0f);
        const ImVec4 cream(0.93f, 0.87f, 0.75f, 1.0f);
        const ImVec4 sand(0.72f, 0.60f, 0.43f, 1.0f);
        const ImVec4 terracotta(0.69f, 0.38f, 0.25f, 1.0f);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 5.0f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, forest);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, moss);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, moss);
        ImGui::PushStyleColor(ImGuiCol_TitleBg, forest);
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive, moss);
        ImGui::PushStyleColor(ImGuiCol_MenuBarBg, forest);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, olive);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(olive.x + 0.08f, olive.y + 0.08f, olive.z + 0.06f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, moss);
        ImGui::PushStyleColor(ImGuiCol_Button, terracotta);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.78f, 0.48f, 0.31f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, sand);
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(terracotta.x, terracotta.y, terracotta.z, 0.72f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.78f, 0.48f, 0.31f, 0.86f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, terracotta);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(sand.x, sand.y, sand.z, 0.55f));
        ImGui::PushStyleColor(ImGuiCol_Text, cream);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, ImVec4(cream.x, cream.y, cream.z, 0.62f));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, terracotta);
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, sand);
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, cream);

        const bool finished = ImGuiFileDialog::Instance()->display(key, flags, min_size);

        ImGui::PopStyleColor(21);
        ImGui::PopStyleVar(3);
        return finished;
    };

    ImGuiFileDialog::Instance()->setFileStyle(
        IGFD_FileStyleByTypeDir, "", ImVec4(0.74f, 0.68f, 0.47f, 1.0f), "[DIR]");
    ImGuiFileDialog::Instance()->setFileStyle(
        IGFD_FileStyleByExtention, ".py", ImVec4(0.80f, 0.70f, 0.48f, 1.0f), "[PY]");
    ImGuiFileDialog::Instance()->setFileStyle(
        IGFD_FileStyleByExtention, ".cs", ImVec4(0.61f, 0.70f, 0.56f, 1.0f), "[CS]");
    ImGuiFileDialog::Instance()->setFileStyle(
        IGFD_FileStyleByExtention, ".dll", ImVec4(0.79f, 0.48f, 0.33f, 1.0f), "[DLL]");

    struct ScriptContext {
        std::vector<SceneEntity>* entities;
        std::vector<std::string>* logs;
    } script_context{&scene_entities, &engine_logs};
    const ScriptEngineApi script_api{
        &script_context,
        [](void* context, const char* message) {
            auto* context_data = static_cast<ScriptContext*>(context);
            context_data->logs->push_back("[Script] " + std::string(message ? message : ""));
        },
        [](void* context) {
            const auto* context_data = static_cast<ScriptContext*>(context);
            return static_cast<int>(context_data->entities->size());
        },
        [](void* context,
           int index,
           char* name,
           int name_capacity,
           float* position,
           float* rotation,
           float* scale) {
            auto* context_data = static_cast<ScriptContext*>(context);
            if (index < 0 ||
                index >= static_cast<int>(context_data->entities->size()) ||
                !name ||
                name_capacity <= 0 ||
                !position ||
                !rotation ||
                !scale) {
                return 0;
            }

            const SceneEntity& entity = (*context_data->entities)[static_cast<std::size_t>(index)];
            const std::size_t name_length =
                std::min(entity.name.size(), static_cast<std::size_t>(name_capacity - 1));
            std::memcpy(name, entity.name.data(), name_length);
            name[name_length] = '\0';
            for (std::size_t i = 0; i < 3; ++i) {
                position[i] = entity.position[static_cast<glm::length_t>(i)];
                rotation[i] = entity.rotation[static_cast<glm::length_t>(i)];
                scale[i] = entity.scale[static_cast<glm::length_t>(i)];
            }
            return 1;
        },
        [](void* context,
           int index,
           const float* position,
           const float* rotation,
           const float* scale) {
            auto* context_data = static_cast<ScriptContext*>(context);
            if (index < 0 ||
                index >= static_cast<int>(context_data->entities->size()) ||
                !position ||
                !rotation ||
                !scale) {
                return 0;
            }

            SceneEntity& entity = (*context_data->entities)[static_cast<std::size_t>(index)];
            entity.position = glm::vec3(position[0], position[1], position[2]);
            entity.rotation = glm::vec3(rotation[0], rotation[1], rotation[2]);
            entity.scale = glm::vec3(scale[0], scale[1], scale[2]);
            return 1;
        }
    };

    const auto compile_csharp_script = [&](const std::filesystem::path& source_path) {
        ScriptResult result;
        std::error_code error;
        const std::filesystem::path build_directory =
            active_project_root / ".luvsick" / "ScriptBuild";
        std::filesystem::create_directories(build_directory, error);
        if (error) {
            result.output = "Could not create C# build directory: " + error.message();
            return result;
        }

        const auto xml_escape = [](const std::string& value) {
            std::string escaped;
            for (const char character : value) {
                switch (character) {
                case '&': escaped += "&amp;"; break;
                case '<': escaped += "&lt;"; break;
                case '>': escaped += "&gt;"; break;
                case '"': escaped += "&quot;"; break;
                case '\'': escaped += "&apos;"; break;
                default: escaped += character; break;
                }
            }
            return escaped;
        };
        const std::filesystem::path absolute_source = std::filesystem::absolute(source_path, error);
        if (error) {
            result.output = "Could not resolve C# source path: " + error.message();
            return result;
        }

        std::string assembly_name = source_path.stem().string();
        for (char& character : assembly_name) {
            if (!std::isalnum(static_cast<unsigned char>(character)) && character != '_') {
                character = '_';
            }
        }
        if (assembly_name.empty()) {
            assembly_name = "Script";
        }
        const std::filesystem::path project_path = build_directory / (assembly_name + ".csproj");
        std::ofstream project_file(project_path, std::ios::trunc);
        if (!project_file) {
            result.output = "Could not create the generated C# project file.";
            return result;
        }
        project_file
            << "<Project Sdk=\"Microsoft.NET.Sdk\">\n"
            << "  <PropertyGroup>\n"
            << "    <TargetFramework>net10.0</TargetFramework>\n"
            << "    <AssemblyName>" << xml_escape(assembly_name) << "</AssemblyName>\n"
            << "    <ImplicitUsings>enable</ImplicitUsings>\n"
            << "    <Nullable>enable</Nullable>\n"
            << "    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>\n"
            << "  </PropertyGroup>\n"
            << "  <ItemGroup>\n"
            << "    <Compile Include=\"" << xml_escape(absolute_source.string()) << "\" />\n"
            << "    <Reference Include=\"Luvsick.ScriptHost\">\n"
            << "      <HintPath>" << xml_escape(LUVSICK_SCRIPT_HOST_DLL) << "</HintPath>\n"
            << "      <Private>false</Private>\n"
            << "    </Reference>\n"
            << "  </ItemGroup>\n"
            << "</Project>\n";
        project_file.close();
        if (!project_file) {
            result.output = "Could not finish writing the generated C# project file.";
            return result;
        }

        const std::filesystem::path build_log_path = build_directory / "build.log";
        posix_spawn_file_actions_t actions;
        int spawn_error = posix_spawn_file_actions_init(&actions);
        if (spawn_error != 0) {
            result.output = "Could not prepare the C# build process: " + std::string(std::strerror(spawn_error));
            return result;
        }
        spawn_error = posix_spawn_file_actions_addopen(
            &actions, STDOUT_FILENO, build_log_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (spawn_error == 0) {
            spawn_error = posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
        }
        if (spawn_error != 0) {
            posix_spawn_file_actions_destroy(&actions);
            result.output = "Could not configure C# build output: " + std::string(std::strerror(spawn_error));
            return result;
        }

        std::string project_path_string = project_path.string();
        char dotnet_executable[] = LUVSICK_DOTNET_EXECUTABLE;
        char build_command[] = "build";
        char configuration_option[] = "--configuration";
        char release_configuration[] = "Release";
        char nologo_option[] = "--nologo";
        std::array<char*, 7> arguments{
            dotnet_executable,
            build_command,
            project_path_string.data(),
            configuration_option,
            release_configuration,
            nologo_option,
            nullptr
        };
        pid_t process_id = 0;
        spawn_error = posix_spawn(
            &process_id,
            LUVSICK_DOTNET_EXECUTABLE,
            &actions,
            nullptr,
            arguments.data(),
            environ);
        posix_spawn_file_actions_destroy(&actions);
        if (spawn_error != 0) {
            result.output = "Could not start the C# compiler: " + std::string(std::strerror(spawn_error));
            return result;
        }

        int process_status = 0;
        pid_t wait_result = 0;
        do {
            wait_result = waitpid(process_id, &process_status, 0);
        } while (wait_result < 0 && errno == EINTR);
        if (wait_result < 0) {
            result.output = "Could not wait for the C# compiler: " + std::string(std::strerror(errno));
            return result;
        }

        std::ifstream build_log(build_log_path, std::ios::binary);
        result.output.assign(std::istreambuf_iterator<char>(build_log), std::istreambuf_iterator<char>());
        if (!WIFEXITED(process_status) || WEXITSTATUS(process_status) != 0) {
            result.output = "C# compilation failed.\n" + result.output;
            return result;
        }

        const std::filesystem::path assembly_path =
            build_directory / "bin" / "Release" / "net10.0" / (assembly_name + ".dll");
        result = scripting_runtime.Run(assembly_path, script_api);
        return result;
    };
    const auto run_code_editor_buffer = [&] {
        std::string extension = code_editor_path.empty()
            ? ".py"
            : code_editor_path.extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });

        const std::string source(code_editor_buffer.data());
        ScriptResult result;
        if (extension == ".py") {
            const std::filesystem::path source_path =
                code_editor_path.empty() ? active_assets_root / "Untitled.py" : code_editor_path;
            result = scripting_runtime.RunPythonSource(source, source_path, script_api);
        } else if (extension == ".cs") {
            if (code_editor_path.empty()) {
                code_editor_error = "Save the C# source before building it.";
                return;
            }
            if (!save_code_file(code_editor_path)) {
                return;
            }
            result = compile_csharp_script(code_editor_path);
        } else {
            code_editor_error = "Use a .py or .cs source file in the editor.";
            return;
        }

        engine_logs.push_back(result.succeeded
            ? "Executed editor script: " + (code_editor_path.empty() ? std::string("Untitled.py") : code_editor_path.filename().string())
            : "Editor script failed.");
        if (!result.output.empty()) {
            engine_logs.push_back(result.output);
        }
        code_editor_error = result.succeeded ? "" : "Script failed. See Output Log for details.";
    };

    const auto create_project = [&] {
        const std::filesystem::path project_name_path(project_name);
        if (project_name_path.empty() || project_name_path == "." || project_name_path == ".." ||
            project_name_path.has_root_path() || project_name_path.has_parent_path() ||
            project_name_path.filename() != project_name_path) {
            project_creation_error = "Enter a project name, not a path.";
            return;
        }

        std::error_code error;
        if (!std::filesystem::is_directory(project_parent_directory, error)) {
            project_creation_error = error
                ? "Project location is unavailable: " + error.message()
                : "Choose an existing folder for the project location.";
            return;
        }

        const std::filesystem::path project_path = project_parent_directory / project_name_path;
        const bool project_created = std::filesystem::create_directory(project_path, error);
        if (error) {
            project_creation_error = "Could not create project folder: " + error.message();
            return;
        }
        if (!project_created) {
            project_creation_error = "A folder with that project name already exists.";
            return;
        }

        const std::filesystem::path assets_path = project_path / "Assets";
        const bool assets_created = std::filesystem::create_directory(assets_path, error);
        if (error || !assets_created) {
            project_creation_error = error
                ? "Could not create the Assets folder: " + error.message()
                : "Could not create the Assets folder.";
            std::error_code cleanup_error;
            std::filesystem::remove(project_path, cleanup_error);
            if (cleanup_error) {
                project_creation_error += " Project folder cleanup failed: " + cleanup_error.message();
            }
            return;
        }

        active_project_root = project_path;
        active_assets_root = assets_path;
        current_content_directory = assets_path;
        project_active = true;
        StopBackgroundAudio();
        project_creation_error.clear();
        engine_logs.push_back("Created project: " + project_path.filename().string());
    };

    glEnable(GL_DEPTH_TEST);

    // Enable drag-and-drop from Finder directly into the viewport
    glfwSetWindowUserPointer(main_window, &scene_entities);
    glfwSetDropCallback(main_window, [](GLFWwindow* window, int count, const char** paths) {
        auto* entities = static_cast<std::vector<SceneEntity>*>(glfwGetWindowUserPointer(window));
        if (!entities) return;

        for (int i = 0; i < count; ++i) {
            SceneEntity entity;
            entity.name = std::filesystem::path(paths[i]).filename().string();
            entity.model = std::make_unique<Model>(paths[i]);
            entities->push_back(std::move(entity));
        }
    });

    while (!glfwWindowShouldClose(main_window)) {
        glfwPollEvents();

        double current_time = glfwGetTime();
        double elapsed_time = current_time - start_time;
        double delta_time = current_time - last_time;
        last_time = current_time;
        if (delta_time > 0.1) delta_time = 0.1;

        bool modal_open = ImGuiFileDialog::Instance()->isOpened();
        if (project_active) {
            camera.Update(main_window, static_cast<float>(delta_time),
                          main_viewport.IsFocused() && !modal_open,
                          ImGui::GetIO().WantCaptureKeyboard || modal_open,
                          main_viewport.camera_speed);

            main_viewport.BeginRender();
            model_shader.use();
            model_shader.setMat4("view", camera.GetViewMatrix());
            model_shader.setMat4("projection", camera.GetProjectionMatrix(main_viewport.GetAspectRatio()));

            for (auto& entity : scene_entities) {
                if (entity.model) {
                    model_shader.setMat4("model", entity.GetModelMatrix());
                    entity.model->Draw(model_shader.ID);
                }
            }
            main_viewport.EndRender();
        }

        // 2. Clear OS Window & Start ImGui Frame
        int display_w, display_h;
        glfwGetFramebufferSize(main_window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ApplyLuvsickTheme();

        if (!project_active) {
            const ImGuiViewport* main_imgui_viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(main_imgui_viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(620.0f, 420.0f), ImGuiCond_Always);
            ImGui::Begin("Welcome to LUVsick", nullptr,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDocking);
            ImGui::Text("Create a project to start building.");
            ImGui::Spacing();
            ImGui::InputText("Project name", project_name, sizeof(project_name));
            ImGui::Spacing();
            ImGui::Text("Location");
            ImGui::TextWrapped("%s", project_parent_directory.empty()
                ? "Choose a parent folder"
                : project_parent_directory.string().c_str());
            if (ImGui::Button("Browse...", ImVec2(110.0f, 0.0f))) {
                open_project_location_picker();
            }
            ImGui::Spacing();
            ImGui::TextDisabled("The project will contain an Assets folder.");
            if (!project_creation_error.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", project_creation_error.c_str());
            }
            ImGui::Spacing();
            if (ImGui::Button("Create Project", ImVec2(-1.0f, 36.0f))) {
                create_project();
            }
            ImGui::End();

            if (display_themed_file_dialog(
                    "ProjectLocationDlg", ImGuiWindowFlags_NoCollapse, ImVec2(720.0f, 480.0f))) {
                if (ImGuiFileDialog::Instance()->isOk()) {
                    project_parent_directory = ImGuiFileDialog::Instance()->getFilePathName();
                    project_creation_error.clear();
                }
                ImGuiFileDialog::Instance()->close();
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(main_window);
            continue;
        }

        // 3. Blender-Style Top Menu Bar (File -> Import)
        const EditorKeybindActions keybind_actions = ProcessEditorKeybinds(modal_open);
        if (keybind_actions.focus_selected &&
            selected_entity_idx >= 0 &&
            selected_entity_idx < static_cast<int>(scene_entities.size())) {
            const auto [target, distance] = scene_entities[selected_entity_idx].GetFocusTargetAndDistance();
            camera.FocusOn({target.x, target.y, target.z}, distance);
        }
        if (keybind_actions.delete_selected &&
            selected_entity_idx >= 0 &&
            selected_entity_idx < static_cast<int>(scene_entities.size())) {
            scene_entities.erase(scene_entities.begin() + selected_entity_idx);
            selected_entity_idx = -1;
        }

        bool trigger_import = keybind_actions.import_model;
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::BeginMenu("Import")) {
                    if (ImGui::MenuItem("3D Model (.obj, .fbx, .gltf, .glb)", "Cmd+I")) {
                        trigger_import = true;
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Scripting")) {
                if (ImGui::MenuItem("New Script")) {
                    reset_code_editor();
                }
                if (ImGui::MenuItem("Open Source in Editor...")) {
                    open_code_picker();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Run Script...")) {
                    open_script_picker();
                }
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        if (trigger_import) {
            open_model_picker();
        }

        // Render File Picker Modal
        ImVec2 minSize = ImVec2(800, 500);
        if (display_themed_file_dialog("ImportModelDlg", ImGuiWindowFlags_NoCollapse, minSize)) {
            if (ImGuiFileDialog::Instance()->isOk()) {
                std::string filePath = ImGuiFileDialog::Instance()->getFilePathName();
                std::filesystem::path p(filePath);

                SceneEntity entity;
                entity.name = p.stem().string();
                entity.model = std::make_unique<Model>(filePath);
                scene_entities.push_back(std::move(entity));
                selected_entity_idx = static_cast<int>(scene_entities.size()) - 1;

                engine_logs.push_back("Imported: " + p.filename().string());
            }
            ImGuiFileDialog::Instance()->close();
        }

        if (display_themed_file_dialog("RunScriptDlg", ImGuiWindowFlags_NoCollapse, minSize)) {
            if (ImGuiFileDialog::Instance()->isOk()) {
                const std::filesystem::path script_path(
                    ImGuiFileDialog::Instance()->getFilePathName());
                const ScriptResult result = scripting_runtime.Run(script_path, script_api);
                if (result.succeeded) {
                    engine_logs.push_back("Executed script: " + script_path.filename().string());
                } else {
                    engine_logs.push_back("Script failed: " + script_path.filename().string());
                }
                if (!result.output.empty()) {
                    engine_logs.push_back(result.output);
                }
            }
            ImGuiFileDialog::Instance()->close();
        }

        if (display_themed_file_dialog("OpenCodeDlg", ImGuiWindowFlags_NoCollapse, minSize)) {
            if (ImGuiFileDialog::Instance()->isOk()) {
                load_code_file(ImGuiFileDialog::Instance()->getFilePathName());
            }
            ImGuiFileDialog::Instance()->close();
        }

        if (display_themed_file_dialog("SaveCodeDlg", ImGuiWindowFlags_NoCollapse, minSize)) {
            if (ImGuiFileDialog::Instance()->isOk()) {
                save_code_file(ImGuiFileDialog::Instance()->getFilePathName());
            }
            ImGuiFileDialog::Instance()->close();
        }


        // 4. DockSpace & Initial Layout
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGuiID dockspace_id = ImGui::GetID("MainEditorDockSpace");
        ImGui::DockSpaceOverViewport(dockspace_id, viewport);

        static bool first_time = true;
        if (first_time) {
            first_time = false;
            ImGui::DockBuilderRemoveNode(dockspace_id);
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->Size);

            ImGuiID dock_main = dockspace_id;
            ImGuiID dock_far_right = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.28f, nullptr, &dock_main);
            ImGuiID dock_right_top = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Right, 0.22f, nullptr, &dock_main);
            ImGuiID dock_right_bottom = ImGui::DockBuilderSplitNode(dock_right_top, ImGuiDir_Down, 0.55f, nullptr, &dock_right_top);
            ImGuiID dock_bottom = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Down, 0.30f, nullptr, &dock_main);
            ImGuiID dock_left = ImGui::DockBuilderSplitNode(dock_main, ImGuiDir_Left, 0.08f, nullptr, &dock_main);

            ImGui::DockBuilderDockWindow("Viewport", dock_main);
            ImGui::DockBuilderDockWindow("Modes", dock_left);
            ImGui::DockBuilderDockWindow("Content Browser", dock_bottom);
            ImGui::DockBuilderDockWindow("Output Log", dock_bottom);
            ImGui::DockBuilderDockWindow("Script Editor", dock_bottom);
            ImGui::DockBuilderDockWindow("World Outliner", dock_right_top);
            ImGui::DockBuilderDockWindow("Details", dock_right_bottom);
            ImGui::DockBuilderDockWindow("Animation Preview", dock_far_right);

            ImGui::DockBuilderFinish(dockspace_id);
        }

        // 5. Draw Viewport & Panels
        main_viewport.DrawUI(elapsed_time, delta_time, titleFont);

        ImGui::Begin("Modes");
        if (ImGui::Button("Import Model", ImVec2(-1, 0))) {
            open_model_picker();
        }
        if (ImGui::Button("Run Script", ImVec2(-1, 0))) {
            open_script_picker();
        }
        ImGui::Separator();
        ImGui::TextDisabled("F: Focus selected");
        ImGui::TextDisabled("Delete / Backspace: Delete selected");
        ImGui::TextDisabled("WASD + Q/E: Move camera");
        ImGui::TextDisabled("Hold RMB: Look around");
        ImGui::TextDisabled("Cmd/Ctrl+I: Import model");
        ImGui::End();

        ImGui::Begin("Script Editor");
        if (ImGui::Button("New")) {
            reset_code_editor();
        }
        ImGui::SameLine();
        if (ImGui::Button("Open...")) {
            open_code_picker();
        }
        ImGui::SameLine();
        if (ImGui::Button("Save")) {
            if (code_editor_path.empty()) {
                open_code_save_picker();
            } else {
                save_code_file(code_editor_path);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Run / Build & Run")) {
            run_code_editor_buffer();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("%s", code_editor_path.empty()
            ? "Untitled.py"
            : code_editor_path.filename().string().c_str());
        if (!code_editor_error.empty()) {
            ImGui::TextColored(ImVec4(0.90f, 0.42f, 0.29f, 1.0f), "%s", code_editor_error.c_str());
        }
        ImGui::InputTextMultiline(
            "##ScriptSource",
            code_editor_buffer.data(),
            code_editor_buffer.size(),
            ImVec2(-1.0f, -1.0f),
            ImGuiInputTextFlags_AllowTabInput);
        ImGui::End();

        ImGui::Begin("Content Browser");
        ImGui::TextDisabled("Project: %s", active_project_root.filename().string().c_str());
        if (ImGui::Button("New Folder")) {
            new_folder_name[0] = '\0';
            asset_folder_error.clear();
            ImGui::OpenPopup("CreateAssetFolderPopup");
        }
        if (current_content_directory != active_assets_root) {
            ImGui::SameLine();
            if (ImGui::Button("Up")) {
                current_content_directory = current_content_directory.parent_path();
            }
        }

        const std::filesystem::path relative_content_path =
            current_content_directory.lexically_relative(active_assets_root);
        const std::string content_location = relative_content_path.empty() || relative_content_path == "."
            ? "Assets"
            : "Assets/" + relative_content_path.generic_string();
        ImGui::TextDisabled("%s", content_location.c_str());

        if (ImGui::BeginPopupModal("CreateAssetFolderPopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::InputText("Folder name", new_folder_name, sizeof(new_folder_name));
            if (!asset_folder_error.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", asset_folder_error.c_str());
            }

            if (ImGui::Button("Create", ImVec2(100.0f, 0.0f))) {
                const std::filesystem::path folder_name_path(new_folder_name);
                if (folder_name_path.empty() || folder_name_path == "." || folder_name_path == ".." ||
                    folder_name_path.has_root_path() || folder_name_path.has_parent_path() ||
                    folder_name_path.filename() != folder_name_path) {
                    asset_folder_error = "Enter a folder name, not a path.";
                } else {
                    std::error_code error;
                    const bool created =
                        std::filesystem::create_directory(current_content_directory / folder_name_path, error);
                    if (error) {
                        asset_folder_error = "Could not create folder: " + error.message();
                    } else if (!created) {
                        asset_folder_error = "An item with that name already exists.";
                    } else {
                        asset_folder_error.clear();
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::Separator();
        ImGui::BeginChild("AssetEntries", ImVec2(0.0f, 0.0f), true);
        std::vector<std::filesystem::path> content_entries;
        std::error_code scan_error;
        std::filesystem::directory_iterator entry(current_content_directory, scan_error);
        const std::filesystem::directory_iterator end;
        while (!scan_error && entry != end) {
            content_entries.push_back(entry->path());
            entry.increment(scan_error);
        }
        if (scan_error) {
            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
                               "Could not read this folder: %s", scan_error.message().c_str());
        }

        std::sort(content_entries.begin(), content_entries.end(),
                  [](const auto& left, const auto& right) {
                      return left.filename().string() < right.filename().string();
                  });
        for (const auto& path : content_entries) {
            std::error_code status_error;
            const std::filesystem::file_status status = std::filesystem::symlink_status(path, status_error);
            if (status_error) {
                ImGui::TextDisabled("[Unavailable] %s", path.filename().string().c_str());
            } else if (std::filesystem::is_directory(status)) {
                const std::string label = "[Folder] " + path.filename().string();
                if (ImGui::Selectable(label.c_str())) {
                    current_content_directory = path;
                }
            } else {
                ImGui::TextUnformatted(path.filename().string().c_str());
            }
        }
        ImGui::EndChild();
        ImGui::End();

        ImGui::Begin("Output Log");
        ImGui::PushFont(titleFont);
        ImGui::Text("FPS: %.0f (%.2f ms)", 1.0 / delta_time, delta_time * 1000.0);
        ImGui::PopFont();
        ImGui::Separator();
        for (const auto& log : engine_logs) {
            ImGui::TextUnformatted(log.c_str());
        }
        ImGui::End();

        // Live World Outliner
        ImGui::Begin("World Outliner");
        for (int i = 0; i < static_cast<int>(scene_entities.size()); i++) {
            bool is_selected = (selected_entity_idx == i);
            if (ImGui::Selectable((scene_entities[i].name + "##" + std::to_string(i)).c_str(), is_selected)) {
                selected_entity_idx = i;
            }
        }
        ImGui::End();

        // Live Details Panel
        ImGui::Begin("Details");
        if (selected_entity_idx >= 0 && selected_entity_idx < static_cast<int>(scene_entities.size())) {
            auto& active = scene_entities[selected_entity_idx];
            ImGui::Text("Object: %s", active.name.c_str());
            ImGui::Separator();
            ImGui::DragFloat3("Position", glm::value_ptr(active.position), 0.05f);
            ImGui::DragFloat3("Rotation", glm::value_ptr(active.rotation), 0.5f);
            ImGui::DragFloat3("Scale",    glm::value_ptr(active.scale),    0.01f);

            ImGui::Spacing();
            if (ImGui::Button("Delete Object", ImVec2(-1, 0))) {
                scene_entities.erase(scene_entities.begin() + selected_entity_idx);
                selected_entity_idx = -1;
            }
        } else {
            ImGui::TextDisabled("Select an object in the World Outliner");
        }
        ImGui::End();

        ImGui::Begin("Animation Preview");
        ImGui::Text("Secondary Viewport");
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(main_window);
    }

    glDeleteProgram(model_shader.ID);
}
