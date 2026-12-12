# FX3 Project Tools — Engine 0.5.3

A zero-runtime-dependency VS Code extension for FX3 projects. It is packaged as a VSIX with Python's standard library; **Node.js and npm are not required to build or install the VSIX**.

## Features

- Automatic activation in FX3 workspaces containing `.fx3proj`, `.fx3scene` or `.fx3mat`.
- JSON syntax highlighting and language configuration for FX3 descriptors, scenes and materials.
- JSON/format diagnostics and validate command.
- **FX3 Object Editor** custom editor for `.fx3scene`: scene object list, add/duplicate/delete, name/type, position, rotation and scale. Changes are applied to the scene document and saved.
- Workspace project info command and FX3 status indicator.

## Build VSIX (no npm)

Requires Python 3.9+:

```powershell
py -3 package_vsix.py
```

This writes `fx3-project-tools-0.2.0.vsix` beside the script.

## Install

```powershell
code --install-extension .\fx3-project-tools-0.2.0.vsix
```

Or run `install.ps1` when the VSIX is beside it; if it is absent, the script builds it with Python and installs it through the VS Code CLI.

Open an FX3 project folder. The extension activates automatically. FX3 project files recommend this extension through `.vscode/extensions.json`; VS Code requires a one-time user approval to install a recommended extension.

## Supported scene format

The Object Editor works with FX3Scene v1 JSON scenes containing an `objects` array. It preserves other top-level fields and object fields when updating supported object properties.
