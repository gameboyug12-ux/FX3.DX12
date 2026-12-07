# FX3.DX12 Editor 0.5.1 — current scope

This is the initial native Win32 editor shell committed on release/0.5.1.

## Included
- Dark UE-inspired layout with top menu/toolbar, World Outliner, central viewport panel, Details/Inspector, Content Browser and status bar.
- Selectable sample Outliner entries and a Play/Stop preview-shell toggle.
- Responsive panel layout on resize; built using Win32/GDI with no third-party UI dependency.
- CMake target xwe_editor, enabled by XWE_BUILD_EDITOR (ON by default); executable output is in the engine output folder.

## Not yet a complete Unreal-style editor
- The viewport is currently a grid/axes preview, not the DX12 scene renderer.
- Outliner rows are demonstration data, not live ECS World entities.
- Inspector values are not editable/bound to component properties.
- Play toggles shell state; it does not launch a game simulation.
- No dock/undock, drag/drop, asset import, scene serialization, gizmos, undo/redo or scripting panels yet.

## Next implementation stages
1. Connect viewport to DX12 renderer and camera/orbit controls.
2. Bind Outliner to ECS entity IDs and Details to reflected component properties.
3. Implement editable transform gizmos, object creation and scene save/load.
4. Add asset browser/import pipeline, play-in-editor lifecycle, undo/redo and dockable panels.
