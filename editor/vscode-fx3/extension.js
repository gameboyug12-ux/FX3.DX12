const vscode = require('vscode');
const fs = require('fs');
const path = require('path');

function activate(context) {
  const diagnostics = vscode.languages.createDiagnosticCollection('fx3');
  context.subscriptions.push(diagnostics);
  function validate(document) {
    if (!document || !['.fx3proj', '.fx3scene', '.fx3mat'].includes(path.extname(document.uri.fsPath))) return;
    const text = document.getText(), issues = [];
    try {
      const data = JSON.parse(text), ext = path.extname(document.uri.fsPath);
      if (ext === '.fx3proj' && data.format !== 'FX3Project')
        issues.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1), 'Expected format "FX3Project".', vscode.DiagnosticSeverity.Warning));
      if (ext === '.fx3mat' && data.format !== 'FX3Material')
        issues.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1), 'Expected format "FX3Material".', vscode.DiagnosticSeverity.Warning));
      if (ext === '.fx3scene' && data.format !== 'FX3Scene')
        issues.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1), 'Expected format "FX3Scene".', vscode.DiagnosticSeverity.Warning));
    } catch (e) {
      const match = /position (\d+)/i.exec(e.message), offset = match ? Math.min(Number(match[1]), text.length) : 0;
      const pos = document.positionAt(offset);
      issues.push(new vscode.Diagnostic(new vscode.Range(pos,pos), 'Invalid JSON: ' + e.message, vscode.DiagnosticSeverity.Error));
    }
    diagnostics.set(document.uri, issues);
  }
  context.subscriptions.push(vscode.workspace.onDidOpenTextDocument(validate));
  context.subscriptions.push(vscode.workspace.onDidChangeTextDocument(e => validate(e.document)));
  context.subscriptions.push(vscode.workspace.onDidSaveTextDocument(document => {
    if (vscode.workspace.getConfiguration('fx3').get('validateOnSave', true)) validate(document);
  }));
  vscode.workspace.textDocuments.forEach(validate);

  const status = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 20);
  status.text = '$(symbol-class) FX3'; status.tooltip = 'FX3 Engine 0.5.3 tools active'; status.show();
  context.subscriptions.push(status);

  context.subscriptions.push(vscode.commands.registerCommand('fx3.validateAsset', () => {
    const doc = vscode.window.activeTextEditor && vscode.window.activeTextEditor.document;
    if (!doc) return vscode.window.showInformationMessage('Open an FX3 asset first.');
    validate(doc);
    const count = diagnostics.get(doc.uri)?.length || 0;
    vscode.window.showInformationMessage(count ? 'FX3 validation: ' + count + ' issue(s).' : 'FX3 asset JSON is valid.');
  }));
  context.subscriptions.push(vscode.commands.registerCommand('fx3.showProjectInfo', () => {
    const folder = vscode.workspace.workspaceFolders && vscode.workspace.workspaceFolders[0];
    if (!folder) return vscode.window.showInformationMessage('Open an FX3 project folder.');
    const descriptor = fs.readdirSync(folder.uri.fsPath).find(f => f.endsWith('.fx3proj'));
    vscode.window.showInformationMessage(descriptor ? 'FX3 project: ' + descriptor : 'Workspace opened; no .fx3proj descriptor found.');
  }));

  const provider = {
    resolveCustomTextEditor(document, panel) {
      panel.webview.options = { enableScripts: true, localResourceRoots: [context.extensionUri] };
      panel.webview.html = objectEditorHtml(panel.webview, context.extensionUri);
      let lastAppliedText = null;
      const sendScene = () => {
        try { panel.webview.postMessage({ type: 'scene', scene: JSON.parse(document.getText()) }); }
        catch (e) { panel.webview.postMessage({ type: 'invalid', message: e.message }); }
      };
      const changed = vscode.workspace.onDidChangeTextDocument(e => {
        if (e.document.uri.toString() !== document.uri.toString()) return;
        if (lastAppliedText === e.document.getText()) { lastAppliedText = null; return; }
        sendScene();
      });
      panel.onDidDispose(() => changed.dispose());
      panel.webview.onDidReceiveMessage(async message => {
        if (message.type === 'ready') return sendScene();
        if (message.type !== 'replaceScene' || !message.scene || !Array.isArray(message.scene.objects)) return;
        const formatted = JSON.stringify(message.scene, null, 2) + '\n';
        const edit = new vscode.WorkspaceEdit();
        const fullRange = new vscode.Range(document.positionAt(0), document.positionAt(document.getText().length));
        edit.replace(document.uri, fullRange, formatted);
        lastAppliedText = formatted;
        const ok = await vscode.workspace.applyEdit(edit);
        if (ok) {
          await document.save();
          panel.webview.postMessage({ type: 'saved' });
        } else {
          lastAppliedText = null;
          panel.webview.postMessage({ type: 'error', message: 'Could not apply scene edit.' });
        }
      });
    }
  };
  context.subscriptions.push(vscode.window.registerCustomEditorProvider(
    'fx3.objectEditor', provider, { webviewOptions: { retainContextWhenHidden: true }, supportsMultipleEditorsPerDocument: false }
  ));
  context.subscriptions.push(vscode.commands.registerCommand('fx3.openObjectEditor', async uri => {
    uri = uri || (vscode.window.activeTextEditor && vscode.window.activeTextEditor.document.uri);
    if (!uri || path.extname(uri.fsPath) !== '.fx3scene') return vscode.window.showInformationMessage('Choose an .fx3scene file.');
    await vscode.commands.executeCommand('vscode.openWith', uri, 'fx3.objectEditor');
  }));
}

function objectEditorHtml(webview, extensionUri) {
  const scriptUri = webview.asWebviewUri(vscode.Uri.joinPath(extensionUri, 'object-editor.js'));
  const nonce = Array.from({length: 32}, () => 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'[Math.floor(Math.random()*62)]).join('');
  return '<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8">' +
    '<meta http-equiv="Content-Security-Policy" content="default-src \'none\'; style-src \'unsafe-inline\'; script-src \'nonce-' + nonce + '\' ' + webview.cspSource + ';">' +
    '<meta name="viewport" content="width=device-width, initial-scale=1.0"><style>' +
    'body{font:13px var(--vscode-font-family);color:var(--vscode-foreground);padding:16px}button,input,select{font:inherit;color:inherit;background:var(--vscode-input-background);border:1px solid var(--vscode-input-border);padding:6px}button{background:var(--vscode-button-background);color:var(--vscode-button-foreground);cursor:pointer;margin:3px}button:hover{background:var(--vscode-button-hoverBackground)}.bar,.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}.bar{margin-bottom:12px}.layout{display:grid;grid-template-columns:minmax(180px,28%) 1fr;gap:16px}.list{border:1px solid var(--vscode-panel-border);padding:8px;min-height:240px}.item{display:block;width:100%;text-align:left;background:transparent;color:var(--vscode-foreground)}.item.active{background:var(--vscode-list-activeSelectionBackground);color:var(--vscode-list-activeSelectionForeground)}label{display:block;margin:12px 0 4px}.axis{display:grid;grid-template-columns:repeat(3,minmax(60px,1fr));gap:6px}.axis input{width:100%;box-sizing:border-box}.hint{opacity:.75}.danger{background:var(--vscode-errorForeground)}' +
    '</style></head><body><h2>FX3 Object Editor</h2><div class="bar"><select id="newType"><option>StaticMesh</option><option>Empty</option><option>Camera</option><option>DirectionalLight</option><option>PointLight</option><option>SpotLight</option></select><button id="add">+ Add Object</button><button id="duplicate">Duplicate</button><button id="delete">Delete</button><span id="status" class="hint">Loading scene…</span></div>' +
    '<div class="layout"><div id="objects" class="list"></div><section><label>Name</label><input id="name" style="width:95%"><label>Type</label><select id="kind"><option>StaticMesh</option><option>Empty</option><option>Camera</option><option>DirectionalLight</option><option>PointLight</option><option>SpotLight</option></select>' +
    '<label>Position (X Y Z)</label><div class="axis" id="position"></div><label>Rotation (X Y Z)</label><div class="axis" id="rotation"></div><label>Scale (X Y Z)</label><div class="axis" id="scale"></div><p class="hint">Changes are written to the .fx3scene document and saved automatically.</p></section></div>' +
    '<script nonce="' + nonce + '" src="' + scriptUri + '"></script></body></html>';
}
function deactivate() {}
module.exports = { activate, deactivate };