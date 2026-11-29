const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('xwe', {
  openFile: () => ipcRenderer.invoke('file:open'),
  saveFile: (filePath, content) => ipcRenderer.invoke('file:save', filePath, content),
  openProject: () => ipcRenderer.invoke('project:open'),
  buildCpp: () => ipcRenderer.invoke('build:cpp'),
  buildCSharp: () => ipcRenderer.invoke('build:csharp')
});
