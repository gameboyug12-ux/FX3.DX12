# FX3 VS Code Project Tools

FX3 project-aware editor support for `.fx3proj`, `.fx3scene` and `.fx3mat` files.

## Install

From this folder, with Node.js installed:

```powershell
npm install
npm run package
code --install-extension .\fx3-project-tools-0.1.0.vsix
```

Open an FX3 project folder in VS Code. The extension activates automatically when a workspace contains an FX3 descriptor/asset. FX3 projects add this extension to `.vscode/extensions.json` so VS Code recommends it on first open.

> VS Code security policy does not permit a project to silently install arbitrary extensions. Installation is a one-time user-approved step; afterwards it activates automatically whenever the FX3 workspace is opened.
