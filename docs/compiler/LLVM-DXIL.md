# LLVM DirectX / DXIL backend

FX3 can optionally discover LLVM from `C:/Program Files/LLVM` and expose
`xwe_compile_llvm_dxil()` for frontend-generated LLVM IR.

## Configure (Windows)

```powershell
cmake -S . -B build -DXWE_ENABLE_LLVM_DXIL=ON
# Override installation root if needed:
cmake -S . -B build -DXWE_ENABLE_LLVM_DXIL=ON -DXWE_LLVM_ROOT="C:/Program Files/LLVM"
```

You can explicitly provide the executable:
```powershell
cmake -S . -B build -DXWE_ENABLE_LLVM_DXIL=ON -DXWE_LLVM_LLC_EXECUTABLE="C:/Program Files/LLVM/bin/llc.exe"
```

A project can register a shader compile rule after LLVM IR is generated:
```cmake
xwe_compile_llvm_dxil(
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/shader.ll"
    "${CMAKE_CURRENT_BINARY_DIR}/shader.dxil"
    "6.6" "pixel")
add_custom_target(shader_dxil DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/shader.dxil")
```

Supported stage names are pixel, vertex, geometry, hull, domain, compute,
library, raygeneration, intersection, anyhit, closesthit, miss, callable,
mesh, and amplification.

## Important

The LLVM DirectX backend is experimental/under active development. Many official
prebuilt LLVM packages do not include it. A custom LLVM build may need
`LLVM_EXPERIMENTAL_TARGETS_TO_BUILD=DirectX`; merely installing LLVM into the
specified directory does not guarantee the `dxil` target exists. This integration
does not yet lower XSL AST to LLVM IR, does not replace DXC, and does not run
DXIL validation. LLVM target support is checked when the registered compile
command executes; keep DXC as the production fallback until DXIL validation
and runtime compatibility tests pass.
