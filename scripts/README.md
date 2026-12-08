# Scripting

The editor embeds CPython and .NET. Scripts execute synchronously in-process and can modify scene entity transforms, so only run scripts and assemblies you trust.

The dockable **Script Editor** can create, open, and save `.py` and `.cs` source files. **Run / Build & Run** executes Python directly or compiles C# against the engine API and runs the resulting assembly. C# build files are generated under the active project’s `.luvsick/ScriptBuild` folder. Python output and script errors appear in the Output Log.

## Python

Choose **Scripting > Run Script** and select a `.py` file. Scripts can import the built-in `engine` module:

```python
import engine

engine.log("Hello from Python")
print(engine.entity_count())
name, position, rotation, scale = engine.get_entity(0)
engine.set_entity_transform(0, (1.0, 2.0, 3.0), rotation, scale)
```

`get_entity(index)` returns `(name, position, rotation, scale)`, where each transform is a 3-value tuple. The sample is [move_first_entity.py](examples/python/move_first_entity.py).

## C#

C# scripts are .NET class-library assemblies. Implement `Luvsick.IScript` and select the resulting `.dll` from **Scripting > Run Script**:

```csharp
using Luvsick;

public sealed class Example : IScript
{
    public void Run(EngineApi engine)
    {
        engine.Log($"Entities: {engine.EntityCount}");
        ScriptEntity entity = engine.GetEntity(0);
        engine.SetEntityTransform(entity.Index, entity.Position, entity.Rotation, entity.Scale);
    }
}
```

Build the sample with `dotnet build scripts/examples/csharp/ExampleScript.csproj -c Release`. The API types are in `build/managed/Luvsick.ScriptHost.dll`; scripts should target .NET 10 and contain exactly one concrete `IScript` implementation.

## Build requirements

Building the editor requires Python 3.9+ development/embedding files, the .NET 10 SDK, and the .NET 10 runtime. CMake builds the managed host alongside the native editor.
