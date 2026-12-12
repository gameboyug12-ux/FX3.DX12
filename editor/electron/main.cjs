const { app, BrowserWindow, dialog, ipcMain } = require('electron');
const path = require('node:path');
const fs = require('node:fs/promises');
const { spawn } = require('node:child_process');

let mainWindow;
let projectRoot = path.resolve(__dirname, '../..');

function run(command, args, cwd) {
  return new Promise((resolve) => {
    const child = spawn(command, args, { cwd, windowsHide: true, shell: false });
    let output = '';
    child.stdout.on('data', chunk => { output += chunk.toString(); });
    child.stderr.on('data', chunk => { output += chunk.toString(); });
    child.on('error', error => resolve({ code: -1, output: error.message }));
    child.on('close', code => resolve({ code, output }));
  });
}

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1440, height: 920, minWidth: 980, minHeight: 640,
    backgroundColor: '#17191f',
    webPreferences: {
      preload: path.join(__dirname, 'preload.cjs'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });
  if (process.env.VITE_DEV_SERVER_URL) {
    mainWindow.loadURL(process.env.VITE_DEV_SERVER_URL);
  } else {
    mainWindow.loadFile(path.join(__dirname, 'dist', 'index.html'));
  }
}

app.whenReady().then(() => {
  ipcMain.handle('file:open', async () => {
    const result = await dialog.showOpenDialog(mainWindow, {
      properties: ['openFile'],
      filters: [{ name: 'C++ and C# source', extensions: ['h','hpp','cpp','c','cs','txt','json','cmake'] }, { name: 'All files', extensions: ['*'] }]
    });
    if (result.canceled || !result.filePaths[0]) return null;
    const filePath = result.filePaths[0];
    return { path: filePath, content: await fs.readFile(filePath, 'utf8') };
  });
  ipcMain.handle('file:save', async (_event, filePath, content) => {
    if (typeof filePath !== 'string' || typeof content !== 'string') throw new Error('Invalid save request');
    const resolved = path.resolve(filePath);
    await fs.writeFile(resolved, content, 'utf8');
    return { path: resolved };
  });
  ipcMain.handle('project:open', async () => {
    const result = await dialog.showOpenDialog(mainWindow, { properties: ['openDirectory'] });
    if (result.canceled || !result.filePaths[0]) return null;
    projectRoot = result.filePaths[0];
    return projectRoot;
  });
  ipcMain.handle('build:cpp', async () => run('cmake', ['--build', 'build', '--config', 'Release'], projectRoot));
  ipcMain.handle('build:csharp', async () => run('dotnet', ['build', 'managed/XWe.CS/XWe.CS.csproj', '--configuration', 'Release'], projectRoot));
  createWindow();
  app.on('activate', () => { if (BrowserWindow.getAllWindows().length === 0) createWindow(); });
});
app.on('window-all-closed', () => { if (process.platform !== 'darwin') app.quit(); });
