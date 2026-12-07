using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

namespace XWe
{
    public enum NativeSdkStatus
    {
        Ok = 0,
        InvalidArgument = 1,
        NotFound = 2,
        IncompatibleAbi = 3,
        ModuleFailure = 4,
        InternalError = 5
    }

    /// <summary>Exception returned by the native XWe SDK bridge.</summary>
    public sealed class NativeSdkException : Exception
    {
        public NativeSdkStatus Status { get; }

        public NativeSdkException(NativeSdkStatus status, string message)
            : base(message)
        {
            Status = status;
        }
    }

    internal sealed class SdkSafeHandle : SafeHandleZeroOrMinusOneIsInvalid
    {
        internal SdkSafeHandle(IntPtr handle) : base(true) { SetHandle(handle); }

        protected override bool ReleaseHandle()
        {
            NativeMethods.Destroy(handle);
            return true;
        }
    }

    internal static class NativeMethods
    {
        private const string Library = "xwe_sdk";

        [DllImport(Library, EntryPoint = "xwe_sdk_get_abi_version", CallingConvention = CallingConvention.Cdecl)]
        internal static extern uint GetAbiVersion();

        [DllImport(Library, EntryPoint = "xwe_sdk_create", CallingConvention = CallingConvention.Cdecl)]
        internal static extern IntPtr Create();

        [DllImport(Library, EntryPoint = "xwe_sdk_destroy", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void Destroy(IntPtr handle);

        [DllImport(Library, EntryPoint = "xwe_sdk_load_module", CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeSdkStatus LoadModule(SdkSafeHandle handle, IntPtr utf8Path, IntPtr error, UIntPtr errorCapacity);

        [DllImport(Library, EntryPoint = "xwe_sdk_unload_module", CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeSdkStatus UnloadModule(SdkSafeHandle handle, IntPtr utf8Name, IntPtr error, UIntPtr errorCapacity);

        [DllImport(Library, EntryPoint = "xwe_sdk_unload_all", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void UnloadAll(SdkSafeHandle handle);

        [DllImport(Library, EntryPoint = "xwe_sdk_loaded_module_count", CallingConvention = CallingConvention.Cdecl)]
        internal static extern UIntPtr LoadedModuleCount(SdkSafeHandle handle);

        [DllImport(Library, EntryPoint = "xwe_sdk_get_loaded_module_name", CallingConvention = CallingConvention.Cdecl)]
        internal static extern UIntPtr GetLoadedModuleName(SdkSafeHandle handle, UIntPtr index, IntPtr buffer, UIntPtr capacity);

        [DllImport(Library, EntryPoint = "xwe_sdk_query_service", CallingConvention = CallingConvention.Cdecl)]
        internal static extern IntPtr QueryService(SdkSafeHandle handle, IntPtr utf8ServiceId);

        [DllImport(Library, EntryPoint = "xwe_sdk_register_service", CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeSdkStatus RegisterService(SdkSafeHandle handle, IntPtr utf8ServiceId, IntPtr service);

        [DllImport(Library, EntryPoint = "xwe_sdk_unregister_service", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void UnregisterService(SdkSafeHandle handle, IntPtr utf8ServiceId, IntPtr service);
    }

    /// <summary>
    /// Managed facade for xwe_sdk.dll. UTF-8 is used for all native string arguments.
    /// Service pointers are borrowed native addresses; they are not managed-object handles.
    /// </summary>
    public sealed class NativeEngineSdk : IDisposable
    {
        private const int ErrorBufferSize = 4096;
        private SdkSafeHandle? _handle;

        public static uint AbiVersion => NativeMethods.GetAbiVersion();

        public NativeEngineSdk()
        {
            IntPtr raw = NativeMethods.Create();
            if (raw == IntPtr.Zero)
                throw new NativeSdkException(NativeSdkStatus.InternalError, "Native xwe_sdk host creation failed. Is xwe_sdk.dll available?");
            _handle = new SdkSafeHandle(raw);
        }

        public void LoadModule(string dllPath)
        {
            if (string.IsNullOrWhiteSpace(dllPath)) throw new ArgumentException("DLL path is required.", nameof(dllPath));
            WithUtf8(dllPath, path =>
            {
                using (var error = AllocErrorBuffer())
                {
                    NativeSdkStatus status = NativeMethods.LoadModule(Handle, path, error.Pointer, (UIntPtr)ErrorBufferSize);
                    ThrowIfFailed(status, error.Pointer);
                }
            });
        }

        public void UnloadModule(string moduleName)
        {
            if (string.IsNullOrWhiteSpace(moduleName)) throw new ArgumentException("Module name is required.", nameof(moduleName));
            WithUtf8(moduleName, name =>
            {
                using (var error = AllocErrorBuffer())
                {
                    NativeSdkStatus status = NativeMethods.UnloadModule(Handle, name, error.Pointer, (UIntPtr)ErrorBufferSize);
                    ThrowIfFailed(status, error.Pointer);
                }
            });
        }

        public void UnloadAll() => NativeMethods.UnloadAll(Handle);

        public IReadOnlyList<string> GetLoadedModules()
        {
            var result = new List<string>();
            ulong count = NativeMethods.LoadedModuleCount(Handle).ToUInt64();
            for (ulong i = 0; i < count; ++i)
            {
                UIntPtr required = NativeMethods.GetLoadedModuleName(Handle, (UIntPtr)i, IntPtr.Zero, UIntPtr.Zero);
                ulong bytes = required.ToUInt64();
                if (bytes == 0 || bytes > int.MaxValue) continue;
                IntPtr buffer = Marshal.AllocHGlobal((int)bytes);
                try
                {
                    NativeMethods.GetLoadedModuleName(Handle, (UIntPtr)i, buffer, (UIntPtr)bytes);
                    result.Add(ReadUtf8(buffer, (int)bytes - 1));
                }
                finally { Marshal.FreeHGlobal(buffer); }
            }
            return result.AsReadOnly();
        }

        public IntPtr QueryService(string serviceId)
        {
            if (string.IsNullOrWhiteSpace(serviceId)) throw new ArgumentException("Service ID is required.", nameof(serviceId));
            return WithUtf8Result(serviceId, id => NativeMethods.QueryService(Handle, id));
        }

        public void RegisterService(string serviceId, IntPtr nativeService)
        {
            if (string.IsNullOrWhiteSpace(serviceId)) throw new ArgumentException("Service ID is required.", nameof(serviceId));
            if (nativeService == IntPtr.Zero) throw new ArgumentException("A non-null native service pointer is required.", nameof(nativeService));
            NativeSdkStatus status = WithUtf8Result(serviceId, id => NativeMethods.RegisterService(Handle, id, nativeService));
            ThrowIfFailed(status, IntPtr.Zero);
        }

        public void UnregisterService(string serviceId, IntPtr nativeService)
        {
            if (string.IsNullOrWhiteSpace(serviceId)) throw new ArgumentException("Service ID is required.", nameof(serviceId));
            WithUtf8(serviceId, id => NativeMethods.UnregisterService(Handle, id, nativeService));
        }

        public void Dispose()
        {
            _handle?.Dispose();
            _handle = null;
            GC.SuppressFinalize(this);
        }

        private SdkSafeHandle Handle
        {
            get
            {
                if (_handle == null || _handle.IsClosed) throw new ObjectDisposedException(nameof(NativeEngineSdk));
                return _handle;
            }
        }

        private static void ThrowIfFailed(NativeSdkStatus status, IntPtr error)
        {
            if (status == NativeSdkStatus.Ok) return;
            string message = error == IntPtr.Zero ? "Native SDK operation failed." : ReadUtf8(error, ErrorBufferSize);
            throw new NativeSdkException(status, string.IsNullOrEmpty(message) ? status.ToString() : message);
        }

        private static string ReadUtf8(IntPtr pointer, int maximumBytes)\n        {\n            int length = 0;\n            while (length < maximumBytes && Marshal.ReadByte(pointer, length) != 0) ++length;\n            byte[] bytes = new byte[length];\n            if (length != 0) Marshal.Copy(pointer, bytes, 0, length);\n            return System.Text.Encoding.UTF8.GetString(bytes);\n        }\n\n        private static void WithUtf8(string value, Action<IntPtr> action)
        {
            byte[] bytes = System.Text.Encoding.UTF8.GetBytes(value + "\0");
            IntPtr memory = Marshal.AllocHGlobal(bytes.Length);
            try { Marshal.Copy(bytes, 0, memory, bytes.Length); action(memory); }
            finally { Marshal.FreeHGlobal(memory); }
        }

        private static T WithUtf8Result<T>(string value, Func<IntPtr, T> action)
        {
            T result = default(T)!;
            WithUtf8(value, pointer => result = action(pointer));
            return result;
        }

        private static NativeBuffer AllocErrorBuffer() => new NativeBuffer(ErrorBufferSize);

        private sealed class NativeBuffer : IDisposable
        {
            internal IntPtr Pointer { get; }
            internal NativeBuffer(int size) { Pointer = Marshal.AllocHGlobal(size); Marshal.WriteByte(Pointer, 0); }
            public void Dispose() { Marshal.FreeHGlobal(Pointer); }
        }
    }
}
