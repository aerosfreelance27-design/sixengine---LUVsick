#pragma once

#include <filesystem>
#include <string>

struct ScriptEngineApi {
    void* context = nullptr;
    void (*log)(void* context, const char* message) = nullptr;
    int (*entity_count)(void* context) = nullptr;
    int (*get_entity)(
        void* context,
        int index,
        char* name,
        int name_capacity,
        float* position,
        float* rotation,
        float* scale) = nullptr;
    int (*set_entity_transform)(
        void* context,
        int index,
        const float* position,
        const float* rotation,
        const float* scale) = nullptr;
};

struct ScriptResult {
    bool succeeded = false;
    std::string output;
};

class ScriptingRuntime {
public:
    ScriptingRuntime() = default;
    ~ScriptingRuntime();

    ScriptingRuntime(const ScriptingRuntime&) = delete;
    ScriptingRuntime& operator=(const ScriptingRuntime&) = delete;

    ScriptResult Run(const std::filesystem::path& script_path, const ScriptEngineApi& api);
    ScriptResult RunPythonSource(
        const std::string& source,
        const std::filesystem::path& source_path,
        const ScriptEngineApi& api);

private:
    bool InitializePython(std::string& error);
    bool InitializeDotnet(std::string& error);

    bool python_initialized_ = false;
    void* hostfxr_library_ = nullptr;
    void* hostfxr_context_ = nullptr;
    void* managed_execute_ = nullptr;
};
