# FX3 UE-style Editor (0.4.5)

A dockable PySide6 editor foundation inspired by the workflow of Unreal Engine 4/5.

## Run from repository root

```powershell
python -m pip install -r editor/pyside6/requirements.txt
python -m editor.ue_style.main
```

Or run `editor\ue_style\run_editor.bat` from the repository root.

## Included

- Main editor window with File, Edit, Actor, View and Tools menus.
- Dockable World Outliner, Details/Inspector, Content Browser and Output Log.
- Place Actors palette with Basic, Lights and Cinematic categories.
- Layers panel with actor visibility toggles and selection.
- World Settings panel for world, physics and renderer metadata.
- Asset Details panel for selected file metadata.
- Statistics panel for scene actor/component counters.
- Viewport controls for grid/axes visibility and Perspective/Top/Front/Side camera presets.
- Command Palette (Ctrl+Shift+P) for common editor actions.
- Perspective-style editor preview with grid, axes, actor markers, selection, orbit, pan and zoom.
- Actor creation, selection, rename, duplicate, delete and visibility editing.
- Transform and basic material editing.
- Scene serialization, validation, save/open, and undo/redo for add/delete operations.
- Asset browser rooted at a selected project folder.
- Project-level AMD FSR Frame Generation selection (opt-in) and GPU D3D12 physics configuration, persisted in the `.fx3proj` descriptor when project settings are saved.

The advanced runtime settings are configuration only. The editor does not yet execute GPU rigid-body simulation or AMD FSR frame generation. The current FSR3 DLL loader is legacy and does not constitute integration with the current AMD FSR SDK/API. See `docs/roadmap/FX3_EDITOR_ADVANCED_SYSTEMS.md` for the staged implementation plan and acceptance gates.

## Honest integration status

The viewport currently draws an editor preview using Qt painting. It is **not** a Direct3D 12 render target. Play/Pause/Stop currently log that runtime integration is pending. The existing FX3 engine opens its own Win32/D3D12 window; hosting its rendering inside this dock requires a native HWND or shared-render-target API. C# script execution requires the separate Mono runtime/API implementation. This editor foundation does not claim those integrations are complete.
