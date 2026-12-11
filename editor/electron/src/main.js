import './style.css';

const root = document.querySelector('#app');
root.innerHTML = `
<header class="topbar"><div class="brand">XWe <span>EDITOR</span></div>
  <button id="project">Open Project</button><div class="path" id="projectPath">FX3.DX12</div>
  <div class="spacer"></div><button id="open">Open File</button><button id="save" class="primary">Save</button>
</header>
<div class="workspace">
  <aside class="sidebar"><div class="side-title">WORKSPACE</div>
    <button class="nav active" data-mode="cpp">C++ SOURCE</button>
    <button class="nav" data-mode="cs">C# SCRIPT</button>
    <div class="side-title tools-title">BUILD TOOLS</div>
    <button id="buildCpp" class="tool">Build C++ Engine</button>
    <button id="buildCs" class="tool">Build C# API</button>
    <div class="side-note">Electron + Node.js desktop shell<br>Native toolchain integration</div>
  </aside>
  <main class="editor-area"><div class="tabs"><div class="tab selected" id="languageTab">C++</div><div class="file-label" id="fileLabel">No file open</div></div>
    <textarea id="editor" spellcheck="false" autocomplete="off" autocapitalize="off" placeholder="// Open a C++ or C# source file to begin editing"></textarea>
    <section class="terminal"><div class="terminal-head">OUTPUT <button id="clear">Clear</button></div><pre id="output">XWe Editor 0.4.5 ready. Select a project folder or open a source file.</pre></section>
  </main>
</div>
<footer><span id="status">Ready</span><span>UTF-8</span><span>Electron runtime</span></footer>`;

const editor = document.querySelector('#editor');
const output = document.querySelector('#output');
const status = document.querySelector('#status');
const fileLabel = document.querySelector('#fileLabel');
const languageTab = document.querySelector('#languageTab');
let currentPath = null;
let mode = 'cpp';
const log = value => { output.textContent = value || '(no output)'; };
const setStatus = value => { status.textContent = value; };

document.querySelectorAll('.nav').forEach(button => button.addEventListener('click', () => {
  mode = button.dataset.mode;
  document.querySelectorAll('.nav').forEach(item => item.classList.toggle('active', item === button));
  languageTab.textContent = mode === 'cpp' ? 'C++' : 'C#';
  setStatus(mode === 'cpp' ? 'C++ workspace selected' : 'C# workspace selected');
}));
document.querySelector('#open').addEventListener('click', async () => {
  try {
    const file = await window.xwe.openFile();
    if (!file) return;
    currentPath = file.path;
    editor.value = file.content;
    fileLabel.textContent = currentPath;
    mode = /\.cs$/i.test(currentPath) ? 'cs' : 'cpp';
    languageTab.textContent = mode === 'cpp' ? 'C++' : 'C#';
    setStatus('Opened ' + currentPath);
  } catch (error) { log(error.message); }
});
document.querySelector('#save').addEventListener('click', async () => {
  if (!currentPath) { setStatus('Open a file before saving'); return; }
  try { await window.xwe.saveFile(currentPath, editor.value); setStatus('Saved ' + currentPath); }
  catch (error) { log(error.message); }
});
document.querySelector('#project').addEventListener('click', async () => {
  const folder = await window.xwe.openProject();
  if (folder) { document.querySelector('#projectPath').textContent = folder; setStatus('Project: ' + folder); }
});
async function build(kind) {
  setStatus('Building ' + kind + '...');
  log('Build started...');
  const result = kind === 'C++' ? await window.xwe.buildCpp() : await window.xwe.buildCSharp();
  log(result.output);
  setStatus(kind + ' build finished with exit code ' + result.code);
}
document.querySelector('#buildCpp').addEventListener('click', () => build('C++'));
document.querySelector('#buildCs').addEventListener('click', () => build('C#'));
document.querySelector('#clear').addEventListener('click', () => log(''));
