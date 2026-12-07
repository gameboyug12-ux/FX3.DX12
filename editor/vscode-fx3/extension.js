const vscode = require('vscode');
const fs = require('fs');
const path = require('path');

function activate(context) {
  const diagnostics = vscode.languages.createDiagnosticCollection('fx3');
  context.subscriptions.push(diagnostics);
  const selector = { language: 'fx3-json' };

  function validate(document) {
    if (!document || !['fx3proj', 'fx3scene', 'fx3mat'].includes(path.extname(document.uri.fsPath).slice(1))) return;
    const text = document.getText();
    const issues = [];
    try {
      const data = JSON.parse(text);
      const ext = path.extname(document.uri.fsPath);
      if (ext === '.fx3proj' && data.format !== 'FX3Project')
        issues.push(new vscode.Diagnostic(new vscode.Range(0,0,0,Math.min(1,document.lineAt(0).text.length)), 'Expected format "FX3Project".', vscode.DiagnosticSeverity.Warning));
      if (ext === '.fx3mat' && data.format !== 'FX3Material')
        issues.push(new vscode.Diagnostic(new vscode.Range(0,0,0,Math.min(1,document.lineAt(0).text.length)), 'Expected format "FX3Material".', vscode.DiagnosticSeverity.Warning));
    } catch (e) {
      const match = /position (\d+)/i.exec(e.message);
      const offset = match ? Math.min(Number(match[1]), text.length) : 0;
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
  status.text = '$(symbol-class) FX3';
  status.tooltip = 'FX3 project tools active';
  status.show();
  context.subscriptions.push(status);

  context.subscriptions.push(vscode.commands.registerCommand('fx3.validateAsset', () => {
    const doc = vscode.window.activeTextEditor && vscode.window.activeTextEditor.document;
    if (!doc) return vscode.window.showInformationMessage('Open an FX3 asset first.');
    validate(doc);
    const count = diagnostics.get(doc.uri)?.length || 0;
    vscode.window.showInformationMessage(count ? `FX3 validation: ${count} issue(s).` : 'FX3 asset JSON is valid.');
  }));

  context.subscriptions.push(vscode.commands.registerCommand('fx3.showProjectInfo', () => {
    const folder = vscode.workspace.workspaceFolders && vscode.workspace.workspaceFolders[0];
    if (!folder) return vscode.window.showInformationMessage('Open an FX3 project folder.');
    const descriptor = fs.readdirSync(folder.uri.fsPath).find(f => f.endsWith('.fx3proj'));
    vscode.window.showInformationMessage(descriptor ? 'FX3 project: ' + descriptor : 'Workspace opened; no .fx3proj descriptor found.');
  }));
}

function deactivate() {}
module.exports = { activate, deactivate };
