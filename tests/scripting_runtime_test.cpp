#include "scripting.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct TestEntity {
    std::string name = "Test Entity";
    std::array<float, 3> position{1.0f, 0.0f, 0.0f};
    std::array<float, 3> rotation{0.0f, 0.0f, 0.0f};
    std::array<float, 3> scale{1.0f, 1.0f, 1.0f};
};

struct TestContext {
    std::vector<TestEntity> entities{TestEntity{}};
    std::vector<std::string> logs;
};

void Log(void* context, const char* message) {
    static_cast<TestContext*>(context)->logs.emplace_back(message ? message : "");
}

int EntityCount(void* context) {
    return static_cast<int>(static_cast<TestContext*>(context)->entities.size());
}

int GetEntity(
    void* context,
    int index,
    char* name,
    int name_capacity,
    float* position,
    float* rotation,
    float* scale) {
    auto& entities = static_cast<TestContext*>(context)->entities;
    if (index < 0 || index >= static_cast<int>(entities.size()) ||
        !name || name_capacity <= 0 || !position || !rotation || !scale) {
        return 0;
    }

    const TestEntity& entity = entities[static_cast<std::size_t>(index)];
    const std::size_t name_length =
        std::min(entity.name.size(), static_cast<std::size_t>(name_capacity - 1));
    std::memcpy(name, entity.name.data(), name_length);
    name[name_length] = '\0';
    std::copy(entity.position.begin(), entity.position.end(), position);
    std::copy(entity.rotation.begin(), entity.rotation.end(), rotation);
    std::copy(entity.scale.begin(), entity.scale.end(), scale);
    return 1;
}

int SetEntityTransform(
    void* context,
    int index,
    const float* position,
    const float* rotation,
    const float* scale) {
    auto& entities = static_cast<TestContext*>(context)->entities;
    if (index < 0 || index >= static_cast<int>(entities.size()) ||
        !position || !rotation || !scale) {
        return 0;
    }

    TestEntity& entity = entities[static_cast<std::size_t>(index)];
    std::copy_n(position, 3, entity.position.begin());
    std::copy_n(rotation, 3, entity.rotation.begin());
    std::copy_n(scale, 3, entity.scale.begin());
    return 1;
}

bool Fail(const std::string& message) {
    std::cerr << message << '\n';
    return false;
}

} // namespace

int main() {
    TestContext context;
    const ScriptEngineApi api{
        &context,
        Log,
        EntityCount,
        GetEntity,
        SetEntityTransform
    };
    ScriptingRuntime runtime;

    const ScriptResult python_result = runtime.Run(SCRIPTING_PYTHON_TEST_PATH, api);
    if (!python_result.succeeded) {
        Fail("Python script failed: " + python_result.output);
        return 1;
    }
    if (context.entities[0].position[0] != 2.0f ||
        context.logs.empty() ||
        context.logs.back() != "Moved Test Entity one unit on the X axis") {
        Fail("Python script did not update the entity and emit its log.");
        return 1;
    }

    const ScriptResult editor_python_result = runtime.RunPythonSource(
        "import engine\n"
        "entity = engine.get_entity(0)\n"
        "engine.set_entity_transform(0, (entity[1][0] + 0.5, *entity[1][1:]), entity[2], entity[3])\n"
        "print('Ran from editor')\n",
        "EditorScript.py",
        api);
    if (!editor_python_result.succeeded ||
        context.entities[0].position[0] != 2.5f ||
        editor_python_result.output.find("Ran from editor") == std::string::npos) {
        Fail("In-memory Python editor script did not run or capture output: " + editor_python_result.output);
        return 1;
    }

    const ScriptResult csharp_result = runtime.Run(SCRIPTING_CSHARP_TEST_PATH, api);
    if (!csharp_result.succeeded) {
        Fail("C# script failed: " + csharp_result.output);
        return 1;
    }
    if (context.entities[0].position[0] != 3.5f ||
        context.logs.back() != "Moved Test Entity one unit on the X axis") {
        Fail("C# script did not update the entity and emit its log.");
        return 1;
    }

    return 0;
}
