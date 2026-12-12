using System;
using System.Runtime.InteropServices;

namespace XWe.RuntimeHost;

/// <summary>
/// Example delegate contract for native-to-managed entry points.
/// Applications can define their own delegates with blittable signatures.
/// </summary>
[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate int NativeScriptEntry(IntPtr engineContext);

/// <summary>
/// Minimal managed-side utility used by sample scripts. The host resolves
/// methods from user assemblies through hostfxr; this class is not a compiler.
/// </summary>
public static class RuntimeInfo
{
    public static string Version => Environment.Version.ToString();
    public static bool Is64Bit => Environment.Is64BitProcess;
}
