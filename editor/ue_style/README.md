# FX3 Editor 0.5.8_s — UE-style PySide6 editor suite

A dockable PySide6 editor workspace styled around the familiar Unreal Editor workflow. This is an independent XWE editor, not Unreal Engine and not feature-equivalent to UE 5.5.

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
- Native Direct3D 12 viewport hosted in the central Qt widget HWND (requires the built `xwe_dx.dll`).
- Actor creation, selection, rename, duplicate, delete and visibility editing.
- Transform and basic material editing.
- Scene serialization, validation, save/open, and undo/redo for add/delete operations.
- Asset browser rooted at a selected project folder.
- Project-level AMD FSR Frame Generation selection (opt-in) and GPU D3D12 physics configuration, persisted in the `.fx3proj` descriptor when project settings are saved.

The advanced runtime settings are configuration only. The editor does not yet execute GPU rigid-body simulation or AMD FSR frame generation. The current FSR3 DLL loader is legacy and does not constitute integration with the current AMD FSR SDK/API. See `docs/roadmap/FX3_EDITOR_ADVANCED_SYSTEMS.md` for the staged implementation plan and acceptance gates.

## Honest integration status

The central viewport now has a C ABI that creates a D3D12 swap chain directly for the native HWND owned by the Qt widget; it does not create a second top-level window. The first embedded-renderer milestone currently displays the engine's existing animated test cube. Scene actor synchronization, picking, editor camera controls, grid/gizmos, and Play-mode scene handoff are not implemented yet. The editor shows a build/runtime status message if `xwe_dx.dll` is unavailable. The D3D12 host path still requires a Windows/MSVC build and runtime validation. C# script execution requires the separate Mono runtime/API implementation.


## UE5.5-style workspace update (0.5.7_s)

The main window theme now uses a refined dark slate palette, dock-title treatment, selected-tab accent, menu/toolbar states, and consistent controls to evoke a contemporary Unreal-like workspace. Existing editor tools and native viewport integration are retained.

**Parity note:** matching UE5.5 visually/workflow-wise is an iterative target, not a claim of feature parity. XWE still lacks full Unreal-grade asset import pipelines, Blueprint graph authoring, production gizmos/manipulators, viewport camera/picking integration, complete Play-in-Editor, profiling, and broad plugin ecosystem.


## Release branch 0.5.8_s

The Python editor package version and main-window branding are synchronized to `0.5.8_s`. Launch with `python -m editor.ue_style.main` (or the repository's `run_editor.bat`). The app is a PySide6 desktop suite; install dependencies from `editor/pyside6/requirements.txt` first.


## Texture Editor and Object Editor

- **PNG Texture Editor**: open/new PNG, alpha-preserving brush and eraser, color picker, brush size, zoom, rotate 90°, horizontal/vertical flip, resize, Save/Save As.
- **Object Editor**: Wavefront OBJ source editor, vertex table, vertex/face counters, face-index range validation, and Save/Save As.
- Open both from **Tools → PNG Texture Editor…** and **Tools → OBJ Object Editor…**.

Scope: texture editor is a basic raster paint/edit utility (not a layered Photoshop-style editor). Object editor currently edits and validates OBJ text/geometry; it is not a full interactive 3D sculpting/modeling tool and does not yet support FBX/glTF authoring.


## PyOpenGL OBJ viewport

Install dependencies with `python -m pip install -r editor/ue_style/requirements.txt`. In the OBJ Object Editor choose **OpenGL View** to launch the interactive PyOpenGL preview (left-drag orbit, right-drag pan, mouse wheel zoom, W toggles wireframe). It is a compatibility-profile preview widget and is separate from the native DX12 runtime renderer.


## 0.5.8_s startup repair and local validation

The Windows launcher is `editor\\ue_style\\run_editor.bat`. It resolves the repository root independently of the current working directory, prefers the Python launcher, checks the Python GUI/viewport dependencies, and installs the declared package requirements when they are missing.

Run a source and scene-format smoke validation from the repository root:

```powershell
py -3 editor/ue_style/validate_editor.py
```

This checks Python syntax for every module in this package and exercises XML `.xweworldscene` and legacy JSON `.fx3scene` save/load round trips. It does not replace a Windows GUI launch test or a native D3D12 integration test.
