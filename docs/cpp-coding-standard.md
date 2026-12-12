# FX3.DX12 C++ API and Coding Standard

## Namespace rule

Use `XWe::` for all project-owned C++ symbols:

```cpp
namespace XWe
{
    class Engine;
}

namespace XWe::Renderer
{
    class RenderDevice;
}
```

Use `std::` only for standard-library entities:

```cpp
#include <memory>
#include <string>

namespace XWe
{
    class Engine
    {
    public:
        explicit Engine(std::string name);
    private:
        std::unique_ptr<class EngineImpl> impl_;
    };
}
```

**Forbidden:** `namespace std { namespace XWe { ... } }`, project types declared in `std`, and public signatures that expose STL types across a binary DLL ABI. The C++ API may use STL internally; external DLL boundaries should use exported C++ interfaces with a controlled compiler/runtime contract or, preferably for Python/C# interoperability, a versioned C ABI with opaque handles and fixed-width types.

## Header rules

- Public headers live under a module's `Public/` directory.
- Private implementation headers live under `Private/`.
- Every public header must compile standalone.
- Use forward declarations where possible.
- Avoid including Windows/D3D12 headers from Core public headers.
- Use `#pragma once` consistently.
- Export only intentional public symbols.

## Ownership and errors

- Use RAII and deterministic destruction.
- Use `std::unique_ptr` for exclusive ownership and `std::shared_ptr` only for genuine shared lifetime.
- Use references or observer pointers for non-owning access.
- Never throw C++ exceptions through a C ABI boundary.
- Define explicit error codes/result structures for ABI calls.
- Check HRESULT values at DirectX boundaries and attach useful diagnostic context.

## Build and quality

- C++20, `/W4`, `/permissive-`, `/Zc:__cplusplus`.
- Add static analysis and formatting checks to CI when the Windows toolchain is available.
- Test Debug and Release.
- Keep module dependencies acyclic and declared in CMake.
- No empty placeholder implementation or dummy DLL.
