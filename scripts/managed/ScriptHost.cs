using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text;

namespace Luvsick;

[StructLayout(LayoutKind.Sequential)]
public unsafe struct NativeEngineApi
{
    public void* Context;
    public delegate* unmanaged[Cdecl]<void*, byte*, void> Log;
    public delegate* unmanaged[Cdecl]<void*, int> EntityCount;
    public delegate* unmanaged[Cdecl]<void*, int, byte*, int, float*, float*, float*, int> GetEntity;
    public delegate* unmanaged[Cdecl]<void*, int, float*, float*, float*, int> SetEntityTransform;
}

public readonly record struct Vector3(float X, float Y, float Z);

public sealed record ScriptEntity(int Index, string Name, Vector3 Position, Vector3 Rotation, Vector3 Scale);

public interface IScript
{
    void Run(EngineApi engine);
}

public sealed unsafe class EngineApi
{
    private readonly NativeEngineApi* _native;

    internal EngineApi(NativeEngineApi* native)
    {
        _native = native;
    }

    public int EntityCount => _native->EntityCount(_native->Context);

    public void Log(string message)
    {
        byte[] utf8Message = Encoding.UTF8.GetBytes(message + '\0');
        fixed (byte* messagePointer = utf8Message)
        {
            _native->Log(_native->Context, messagePointer);
        }
    }

    public ScriptEntity GetEntity(int index)
    {
        Span<byte> nameBuffer = stackalloc byte[1024];
        Span<float> position = stackalloc float[3];
        Span<float> rotation = stackalloc float[3];
        Span<float> scale = stackalloc float[3];

        fixed (byte* namePointer = nameBuffer)
        fixed (float* positionPointer = position)
        fixed (float* rotationPointer = rotation)
        fixed (float* scalePointer = scale)
        {
            if (_native->GetEntity(
                    _native->Context,
                    index,
                    namePointer,
                    nameBuffer.Length,
                    positionPointer,
                    rotationPointer,
                    scalePointer) == 0)
            {
                throw new ArgumentOutOfRangeException(nameof(index), "No scene entity exists at that index.");
            }
        }

        int nameLength = nameBuffer.IndexOf((byte)0);
        if (nameLength < 0)
        {
            nameLength = nameBuffer.Length;
        }

        string name = Encoding.UTF8.GetString(nameBuffer[..nameLength]);
        return new ScriptEntity(
            index,
            name,
            new Vector3(position[0], position[1], position[2]),
            new Vector3(rotation[0], rotation[1], rotation[2]),
            new Vector3(scale[0], scale[1], scale[2]));
    }

    public void SetEntityTransform(int index, Vector3 position, Vector3 rotation, Vector3 scale)
    {
        Span<float> positionValues = stackalloc float[] { position.X, position.Y, position.Z };
        Span<float> rotationValues = stackalloc float[] { rotation.X, rotation.Y, rotation.Z };
        Span<float> scaleValues = stackalloc float[] { scale.X, scale.Y, scale.Z };

        fixed (float* positionPointer = positionValues)
        fixed (float* rotationPointer = rotationValues)
        fixed (float* scalePointer = scaleValues)
        {
            if (_native->SetEntityTransform(
                    _native->Context,
                    index,
                    positionPointer,
                    rotationPointer,
                    scalePointer) == 0)
            {
                throw new ArgumentOutOfRangeException(nameof(index), "No scene entity exists at that index.");
            }
        }
    }
}

public static unsafe class ScriptHost
{
    static ScriptHost()
    {
        AssemblyLoadContext.Default.Resolving += ResolveScriptHostAssembly;
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    public static int Execute(byte* assemblyPath, NativeEngineApi* nativeApi, byte* errorBuffer, int errorBufferCapacity)
    {
        try
        {
            if (assemblyPath == null || nativeApi == null)
            {
                throw new ArgumentException("The script path and engine API are required.");
            }

            string path = Marshal.PtrToStringUTF8((IntPtr)assemblyPath)
                ?? throw new ArgumentException("The script assembly path is invalid.");
            Assembly assembly = AssemblyLoadContext.Default.LoadFromAssemblyPath(Path.GetFullPath(path));
            Type[] scriptTypes = assembly.GetTypes()
                .Where(type => !type.IsAbstract && typeof(IScript).IsAssignableFrom(type))
                .ToArray();

            if (scriptTypes.Length != 1)
            {
                throw new InvalidOperationException(
                    $"Expected exactly one concrete IScript implementation, found {scriptTypes.Length}.");
            }

            if (Activator.CreateInstance(scriptTypes[0]) is not IScript script)
            {
                throw new InvalidOperationException($"Could not create {scriptTypes[0].FullName}.");
            }

            script.Run(new EngineApi(nativeApi));
            return 0;
        }
        catch (Exception exception)
        {
            WriteError(errorBuffer, errorBufferCapacity, exception.ToString());
            return 1;
        }
    }

    private static Assembly? ResolveScriptHostAssembly(
        AssemblyLoadContext context,
        AssemblyName assemblyName)
    {
        Assembly hostAssembly = typeof(IScript).Assembly;
        return AssemblyName.ReferenceMatchesDefinition(assemblyName, hostAssembly.GetName())
            ? hostAssembly
            : null;
    }

    private static void WriteError(byte* destination, int capacity, string message)
    {
        if (destination == null || capacity <= 0)
        {
            return;
        }

        byte[] utf8Message = Encoding.UTF8.GetBytes(message);
        int length = Math.Min(utf8Message.Length, capacity - 1);
        utf8Message.AsSpan(0, length).CopyTo(new Span<byte>(destination, capacity));
        destination[length] = 0;
    }
}

internal static class Program
{
    private static void Main()
    {
    }
}
