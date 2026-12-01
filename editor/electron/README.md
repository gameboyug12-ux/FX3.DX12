# XWe Electron Editor 0.4.5

A custom Electron desktop shell for editing C++ and C# source files and invoking the repository build toolchains.

## Requirements

- Node.js 20+
- npm
- CMake and a configured Visual Studio C++ toolchain for native builds
- .NET SDK for the managed API build

## Run

```powershell
cd editor/electron
npm install
npm run dev:app

# Or, on Windows, run editor\\electron\\run_editor.bat from the repository root
```

## Package renderer

```powershell
npm run build
npm start
```

The editor provides native file open/save, project-folder selection, CMake build invocation (`cmake --build build --config Release`) and C# API build invocation (`dotnet build managed/XWe.CS/XWe.CS.csproj --configuration Release`).

Electron's Node/V8 runtime hosts the editor UI and its desktop integration. It does not execute C++ or C# source itself: C++ uses the installed CMake/MSVC toolchain, and C# uses the installed .NET SDK. The C# project currently targets netstandard2.0 and is an API assembly; a Mono embedding runtime and native callback bridge are separate engine work.

The editor is an initial source-editing/build shell, not yet a full UE-style scene editor and not yet connected to the live engine viewport. Its code surface is a basic text editor; syntax highlighting, language services, debugging, project indexing and engine viewport embedding remain future work.
