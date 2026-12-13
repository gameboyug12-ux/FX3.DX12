# Static-link build mode

Configure with `-DXWE_BUILD_STATIC_ENGINE=ON` to change CMake module targets
from shared libraries to static archives (`.lib` on MSVC, `.a` on GCC/Clang).

Windows/MSVC x64 example:

```powershell
cmake -S . -B build-static -A x64 -DXWE_BUILD_STATIC_ENGINE=ON -DXWE_BUILD_ENGINE=ON -DXWE_BUILD_DX12_BACKEND=ON -DXWE_BUILD_GAME0=OFF
cmake --build build-static --config Release
```

Link archive targets directly into your game executable:
`target_link_libraries(Game PRIVATE xwe_dx xwehal xwe_script xwe_assets)`.
CMake propagates target dependencies for in-tree consumers. External consumers
must link required archives and Windows system libraries explicitly.

Limitations:
- This is a mode switch for CMake targets declared SHARED; it does not merge all
  components into one monolithic archive.
- Runtime plugin-loading APIs and third-party DLL dependencies are not
  automatically removed or converted.
- DX12/DXR depends on Windows system libraries and drivers, not embedded in the
  static archive.
- Validate export/import macros and perform a full MSVC link of a representative
  Game.exe on Windows before treating static mode as production verified.
