#include "scripting.h"

#if __has_include(<Python.h>)
#include <Python.h>
#elif __has_include(<Python/Python.h>)
#include <Python/Python.h>
#else
#error "Python headers are required to build the scripting runtime"
#endif
#include <coreclr_delegates.h>
#include <hostfxr.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

extern "C" PyObject* PyInit_engine();

namespace {

thread_local const ScriptEngineApi* active_engine_api = nullptr;

struct PyObjectDeleter {
    void operator()(PyObject* object) const {
        Py_XDECREF(object);
    }
};

using PyObjectPtr = std::unique_ptr<PyObject, PyObjectDeleter>;

PyObject* EngineLog(PyObject*, PyObject* args) {
    const char* message = nullptr;
    if (!PyArg_ParseTuple(args, "s", &message)) {
        return nullptr;
    }
    if (!active_engine_api || !active_engine_api->log) {
        PyErr_SetString(PyExc_RuntimeError, "The engine logging API is unavailable.");
        return nullptr;
    }

    active_engine_api->log(active_engine_api->context, message);
    Py_RETURN_NONE;
}

PyObject* EngineEntityCount(PyObject*, PyObject*) {
    if (!active_engine_api || !active_engine_api->entity_count) {
        PyErr_SetString(PyExc_RuntimeError, "The engine entity API is unavailable.");
        return nullptr;
    }
    return PyLong_FromLong(active_engine_api->entity_count(active_engine_api->context));
}

PyObject* EngineGetEntity(PyObject*, PyObject* args) {
    int index = 0;
    if (!PyArg_ParseTuple(args, "i", &index)) {
        return nullptr;
    }
    if (!active_engine_api || !active_engine_api->get_entity) {
        PyErr_SetString(PyExc_RuntimeError, "The engine entity API is unavailable.");
        return nullptr;
    }

    std::array<char, 1024> name{};
    std::array<float, 3> position{};
    std::array<float, 3> rotation{};
    std::array<float, 3> scale{};
    if (!active_engine_api->get_entity(
            active_engine_api->context,
            index,
            name.data(),
            static_cast<int>(name.size()),
            position.data(),
            rotation.data(),
            scale.data())) {
        PyErr_SetString(PyExc_IndexError, "No scene entity exists at that index.");
        return nullptr;
    }

    return Py_BuildValue(
        "(s(fff)(fff)(fff))",
        name.data(),
        position[0], position[1], position[2],
        rotation[0], rotation[1], rotation[2],
        scale[0], scale[1], scale[2]);
}

bool ReadVector3(PyObject* object, std::array<float, 3>& output, const char* argument_name) {
    PyObjectPtr sequence(PySequence_Fast(object, "transform values must be 3-item sequences"));
    if (!sequence) {
        return false;
    }
    if (PySequence_Fast_GET_SIZE(sequence.get()) != 3) {
        PyErr_Format(PyExc_ValueError, "%s must contain exactly 3 values", argument_name);
        return false;
    }

    for (Py_ssize_t i = 0; i < 3; ++i) {
        const double value = PyFloat_AsDouble(PySequence_Fast_GET_ITEM(sequence.get(), i));
        if (PyErr_Occurred()) {
            return false;
        }
        output[static_cast<std::size_t>(i)] = static_cast<float>(value);
    }
    return true;
}

PyObject* EngineSetEntityTransform(PyObject*, PyObject* args) {
    int index = 0;
    PyObject* position_object = nullptr;
    PyObject* rotation_object = nullptr;
    PyObject* scale_object = nullptr;
    if (!PyArg_ParseTuple(args, "iOOO", &index, &position_object, &rotation_object, &scale_object)) {
        return nullptr;
    }
    if (!active_engine_api || !active_engine_api->set_entity_transform) {
        PyErr_SetString(PyExc_RuntimeError, "The engine entity API is unavailable.");
        return nullptr;
    }

    std::array<float, 3> position{};
    std::array<float, 3> rotation{};
    std::array<float, 3> scale{};
    if (!ReadVector3(position_object, position, "position") ||
        !ReadVector3(rotation_object, rotation, "rotation") ||
        !ReadVector3(scale_object, scale, "scale")) {
        return nullptr;
    }

    if (!active_engine_api->set_entity_transform(
            active_engine_api->context,
            index,
            position.data(),
            rotation.data(),
            scale.data())) {
        PyErr_SetString(PyExc_IndexError, "No scene entity exists at that index.");
        return nullptr;
    }
    Py_RETURN_NONE;
}

PyMethodDef engine_methods[] = {
    {"log", EngineLog, METH_VARARGS, "Write a message to the engine output log."},
    {"entity_count", EngineEntityCount, METH_NOARGS, "Return the number of scene entities."},
    {"get_entity", EngineGetEntity, METH_VARARGS, "Get an entity name and transform by index."},
    {"set_entity_transform", EngineSetEntityTransform, METH_VARARGS, "Set an entity transform by index."},
    {nullptr, nullptr, 0, nullptr}
};

PyModuleDef engine_module = {
    PyModuleDef_HEAD_INIT,
    "engine",
    "LUVsick engine scripting API",
    -1,
    engine_methods
};

ScriptResult RunPythonSourceCode(
    const std::string& source,
    const std::filesystem::path& source_path,
    const ScriptEngineApi& api) {
    ScriptResult result;
    PyObjectPtr sys_module(PyImport_ImportModule("sys"));
    PyObjectPtr io_module(PyImport_ImportModule("io"));
    if (!sys_module || !io_module) {
        PyErr_Print();
        result.output = "Could not initialize Python output capture.";
        return result;
    }

    PyObjectPtr string_io_type(PyObject_GetAttrString(io_module.get(), "StringIO"));
    PyObjectPtr output_buffer(string_io_type ? PyObject_CallNoArgs(string_io_type.get()) : nullptr);
    PyObjectPtr old_stdout(PyObject_GetAttrString(sys_module.get(), "stdout"));
    PyObjectPtr old_stderr(PyObject_GetAttrString(sys_module.get(), "stderr"));
    if (!output_buffer || !old_stdout || !old_stderr) {
        PyErr_Print();
        result.output = "Could not redirect Python output.";
        return result;
    }
    if (PyObject_SetAttrString(sys_module.get(), "stdout", output_buffer.get()) != 0) {
        PyErr_Print();
        result.output = "Could not redirect Python stdout.";
        return result;
    }
    if (PyObject_SetAttrString(sys_module.get(), "stderr", output_buffer.get()) != 0) {
        PyObject_SetAttrString(sys_module.get(), "stdout", old_stdout.get());
        PyErr_Print();
        result.output = "Could not redirect Python stderr.";
        return result;
    }

    PyObjectPtr globals(PyDict_New());
    const std::string filename = source_path.string();
    PyObjectPtr python_filename(PyUnicode_DecodeFSDefault(filename.c_str()));
    bool globals_ready = globals && python_filename &&
        PyDict_SetItemString(globals.get(), "__builtins__", PyEval_GetBuiltins()) == 0 &&
        PyDict_SetItemString(globals.get(), "__file__", python_filename.get()) == 0;
    const std::filesystem::path source_directory = source_path.parent_path();
    if (globals_ready && !source_directory.empty()) {
        PyObjectPtr python_path(PyObject_GetAttrString(sys_module.get(), "path"));
        const std::string directory = source_directory.string();
        PyObjectPtr python_directory(PyUnicode_DecodeFSDefault(directory.c_str()));
        globals_ready = python_path && python_directory &&
            PyList_Append(python_path.get(), python_directory.get()) == 0;
    }
    if (globals_ready) {
        PyObjectPtr module_name(PyUnicode_FromString("__main__"));
        globals_ready = module_name &&
            PyDict_SetItemString(globals.get(), "__name__", module_name.get()) == 0;
    }

    const ScriptEngineApi* previous_api = active_engine_api;
    active_engine_api = &api;
    PyObjectPtr execution_result(
        globals_ready
            ? PyRun_StringFlags(source.c_str(), Py_file_input, globals.get(), globals.get(), nullptr)
            : nullptr);
    active_engine_api = previous_api;

    if (!execution_result && PyErr_Occurred()) {
        PyErr_Print();
    }
    PyObject_SetAttrString(sys_module.get(), "stdout", old_stdout.get());
    PyObject_SetAttrString(sys_module.get(), "stderr", old_stderr.get());

    PyObjectPtr get_value_method(PyObject_GetAttrString(output_buffer.get(), "getvalue"));
    PyObjectPtr captured_output(
        get_value_method ? PyObject_CallNoArgs(get_value_method.get()) : nullptr);
    if (captured_output && PyUnicode_Check(captured_output.get())) {
        if (const char* text = PyUnicode_AsUTF8(captured_output.get())) {
            result.output = text;
        }
    }
    if (PyErr_Occurred()) {
        PyErr_Print();
        if (result.output.empty()) {
            result.output = "Python script execution failed; see stderr for details.";
        }
    }

    result.succeeded = execution_result != nullptr;
    return result;
}

ScriptResult RunPythonFile(const std::filesystem::path& script_path, const ScriptEngineApi& api) {
    std::ifstream script_file(script_path, std::ios::binary);
    if (!script_file) {
        return {false, "Could not open Python script: " + script_path.string()};
    }

    const std::string source{
        std::istreambuf_iterator<char>(script_file),
        std::istreambuf_iterator<char>()};
    if (script_file.bad()) {
        return {false, "Could not read Python script: " + script_path.string()};
    }
    return RunPythonSourceCode(source, script_path, api);
}

using ManagedExecuteFn = int (CORECLR_DELEGATE_CALLTYPE *)(
    const char_t* script_path,
    const ScriptEngineApi* api,
    char_t* error_buffer,
    int error_buffer_capacity);

} // namespace

extern "C" PyObject* PyInit_engine() {
    return PyModule_Create(&engine_module);
}

ScriptingRuntime::~ScriptingRuntime() {
    if (hostfxr_context_) {
        using HostfxrCloseFn = hostfxr_close_fn;
        auto close_context = reinterpret_cast<HostfxrCloseFn>(
            dlsym(hostfxr_library_, "hostfxr_close"));
        if (close_context) {
            close_context(hostfxr_context_);
        }
    }
    if (hostfxr_library_) {
        dlclose(hostfxr_library_);
    }
    if (python_initialized_ && Py_IsInitialized()) {
        Py_FinalizeEx();
    }
}

bool ScriptingRuntime::InitializePython(std::string& error) {
    if (python_initialized_) {
        return true;
    }
    if (Py_IsInitialized()) {
        error = "Python was initialized before the engine scripting module was registered.";
        return false;
    }
    if (PyImport_AppendInittab("engine", &PyInit_engine) == -1) {
        error = "Could not register the built-in Python engine module.";
        return false;
    }

    Py_Initialize();
    if (!Py_IsInitialized()) {
        error = "Could not initialize the embedded Python runtime.";
        return false;
    }
    python_initialized_ = true;
    return true;
}

bool ScriptingRuntime::InitializeDotnet(std::string& error) {
    if (managed_execute_) {
        return true;
    }

    void* hostfxr_library = dlopen(LUVSICK_HOSTFXR_PATH, RTLD_NOW | RTLD_LOCAL);
    if (!hostfxr_library) {
        const char* load_error = dlerror();
        error = "Could not load .NET hostfxr: " +
            std::string(load_error ? load_error : "unknown dynamic loader error");
        return false;
    }

    auto initialize_runtime = reinterpret_cast<hostfxr_initialize_for_runtime_config_fn>(
        dlsym(hostfxr_library, "hostfxr_initialize_for_runtime_config"));
    auto get_runtime_delegate = reinterpret_cast<hostfxr_get_runtime_delegate_fn>(
        dlsym(hostfxr_library, "hostfxr_get_runtime_delegate"));
    auto close_context = reinterpret_cast<hostfxr_close_fn>(
        dlsym(hostfxr_library, "hostfxr_close"));
    if (!initialize_runtime || !get_runtime_delegate || !close_context) {
        dlclose(hostfxr_library);
        error = "The installed .NET hostfxr is missing required hosting functions.";
        return false;
    }

    hostfxr_handle context = nullptr;
    const auto release_hostfxr = [&] {
        if (context) {
            close_context(context);
        }
        dlclose(hostfxr_library);
    };
    const int initialize_result =
        initialize_runtime(LUVSICK_SCRIPT_HOST_RUNTIME_CONFIG, nullptr, &context);
    if (initialize_result < 0 || !context) {
        release_hostfxr();
        error = "Could not initialize the embedded .NET runtime (hostfxr status " +
            std::to_string(initialize_result) + ").";
        return false;
    }

    void* runtime_delegate = nullptr;
    const int delegate_result =
        get_runtime_delegate(context, hdt_load_assembly_and_get_function_pointer, &runtime_delegate);
    if (delegate_result < 0 || !runtime_delegate) {
        release_hostfxr();
        error = "Could not obtain the .NET assembly-loading delegate (hostfxr status " +
            std::to_string(delegate_result) + ").";
        return false;
    }

    auto load_assembly = reinterpret_cast<load_assembly_and_get_function_pointer_fn>(runtime_delegate);
    void* managed_entry_point = nullptr;
    const int load_result = load_assembly(
        LUVSICK_SCRIPT_HOST_DLL,
        "Luvsick.ScriptHost, Luvsick.ScriptHost",
        "Execute",
        UNMANAGEDCALLERSONLY_METHOD,
        nullptr,
        &managed_entry_point);
    if (load_result != 0 || !managed_entry_point) {
        release_hostfxr();
        error = "Could not load the managed scripting entry point (status " +
            std::to_string(load_result) + ").";
        return false;
    }

    hostfxr_library_ = hostfxr_library;
    hostfxr_context_ = context;
    managed_execute_ = managed_entry_point;
    return true;
}

ScriptResult ScriptingRuntime::Run(
    const std::filesystem::path& script_path,
    const ScriptEngineApi& api) {
    ScriptResult result;
    if (!api.log || !api.entity_count || !api.get_entity || !api.set_entity_transform) {
        result.output = "The engine scripting API is incomplete.";
        return result;
    }

    std::string extension = script_path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });

    std::string initialization_error;
    if (extension == ".py") {
        if (!InitializePython(initialization_error)) {
            result.output = std::move(initialization_error);
            return result;
        }

        const PyGILState_STATE gil_state = PyGILState_Ensure();
        result = RunPythonFile(script_path, api);
        PyGILState_Release(gil_state);
        return result;
    }

    if (extension == ".dll") {
        if (!InitializeDotnet(initialization_error)) {
            result.output = std::move(initialization_error);
            return result;
        }

        std::array<char, 8192> error_buffer{};
        const std::string native_path = script_path.string();
        auto execute = reinterpret_cast<ManagedExecuteFn>(managed_execute_);
        const int execution_result = execute(
            native_path.c_str(),
            &api,
            error_buffer.data(),
            static_cast<int>(error_buffer.size()));
        result.succeeded = execution_result == 0;
        if (!result.succeeded) {
            result.output = error_buffer.data()[0]
                ? error_buffer.data()
                : "The C# script failed without returning an error message.";
        }
        return result;
    }

    result.output = "Unsupported script type. Choose a .py file or a compiled C# .dll.";
    return result;
}

ScriptResult ScriptingRuntime::RunPythonSource(
    const std::string& source,
    const std::filesystem::path& source_path,
    const ScriptEngineApi& api) {
    ScriptResult result;
    if (!api.log || !api.entity_count || !api.get_entity || !api.set_entity_transform) {
        result.output = "The engine scripting API is incomplete.";
        return result;
    }

    std::string initialization_error;
    if (!InitializePython(initialization_error)) {
        result.output = std::move(initialization_error);
        return result;
    }

    const PyGILState_STATE gil_state = PyGILState_Ensure();
    result = RunPythonSourceCode(source, source_path, api);
    PyGILState_Release(gil_state);
    return result;
}
