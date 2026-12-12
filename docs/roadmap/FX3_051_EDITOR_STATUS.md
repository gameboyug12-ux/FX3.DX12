# FX3.DX12 Editor 0.5.1 — current scope

The editor target is now a Qt 6 Widgets application on release/0.5.1 (replacing the Win32/GDI shell as the configured `xwe_editor`).

## Included
- Qt6 QMainWindow with dockable World Outliner, central viewport placeholder, Details/Inspector, Content Browser, Output Log and toolbar/status bar.
- Selectable sample Outliner entries and a Play/Stop preview-shell toggle.
- Responsive panel layout on resize; requires Qt 6 Widgets.
- Startup DXR diagnostics: creates a D3D12 device, checks OPTIONS5 raytracing tier, initializes the existing DXR API and attempts to create the pathtrace state object from `engine/shaders/pathtrace.dxil`.
- Failed PSO/state-object creation is displayed in a Qt warning dialog and Output Log with HRESULT and resolved DXIL path.
- DXR capability/pipeline failure is surfaced in the viewport/status bar with HRESULT rather than a generic preview error.
- CMake target xwe_editor, enabled by XWE_BUILD_EDITOR (ON by default); executable output is in the engine output folder.

## Not yet a complete Unreal-style editor
- The viewport is currently a grid/axes preview, not a DX12 scene renderer. DXR device and state-object initialization are now attempted, but acceleration-structure scene setup, ray dispatch, output texture, swapchain presentation and resize handling are not wired into the viewport.
- Outliner rows are demonstration data, not live ECS World entities.
- Inspector values are not editable/bound to component properties.
- Play toggles shell state; it does not launch a game simulation.
- No dock/undock, drag/drop, asset import, scene serialization, gizmos, undo/redo or scripting panels yet.

## Build prerequisites\n- Qt 6 Widgets must be discoverable by CMake (`CMAKE_PREFIX_PATH` / Qt6_DIR).\n- Use `windeployqt` on the built editor executable when packaging Qt runtime DLLs/plugins.\n\n## Next implementation stages
1. Complete viewport DXR dispatch path: scene BLAS/TLAS, descriptor heap/SBT, UAV output, swapchain copy/present and resize lifecycle; then add camera/orbit controls.
2. Bind Outliner to ECS entity IDs and Details to reflected component properties.
3. Implement editable transform gizmos, object creation and scene save/load.
4. Add asset browser/import pipeline, play-in-editor lifecycle, undo/redo and dockable panels.
