#!/usr/bin/env python3
"""Create a VS Code VSIX using only Python's standard library (no npm/vsce)."""
from __future__ import annotations
import json
import pathlib
import sys
import zipfile
from xml.sax.saxutils import escape

ROOT = pathlib.Path(__file__).resolve().parent
PACKAGE = json.loads((ROOT / "package.json").read_text(encoding="utf-8"))
VERSION = PACKAGE["version"]
OUT = ROOT / f'{PACKAGE["name"]}-{VERSION}.vsix'
PUBLISHER = PACKAGE["publisher"]
NAME = PACKAGE["name"]
DISPLAY = PACKAGE.get("displayName", NAME)
DESCRIPTION = PACKAGE.get("description", "")

content_types = """<?xml version="1.0" encoding="utf-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension="json" ContentType="application/json"/>
  <Default Extension="js" ContentType="application/javascript"/>
  <Default Extension="md" ContentType="text/markdown"/>
  <Default Extension="ps1" ContentType="text/plain"/>
  <Default Extension="xml" ContentType="text/xml"/>
  <Default Extension="vsixmanifest" ContentType="text/xml"/>
  <Override PartName="/extension.vsixmanifest" ContentType="text/xml"/>
</Types>
"""
manifest = f"""<?xml version="1.0" encoding="utf-8"?>
<PackageManifest xmlns="http://schemas.microsoft.com/developer/vsx-schemas/2011" Version="2.0.0">
  <Metadata>
    <Identity Language="en-US" Id="{escape(NAME)}" Version="{escape(VERSION)}" Publisher="{escape(PUBLISHER)}"/>
    <DisplayName>{escape(DISPLAY)}</DisplayName>
    <Description xml:space="preserve">{escape(DESCRIPTION)}</Description>
    <Tags>FX3,scene,object-editor,game-engine</Tags>
    <Categories>Programming Languages;Other</Categories>
    <GalleryFlags>Public</GalleryFlags>
    <Properties>
      <Property Id="Microsoft.VisualStudio.Code.Engine" Value="{escape(PACKAGE['engines']['vscode'])}"/>
    </Properties>
  </Metadata>
  <Installation><InstallationTarget Id="Microsoft.VisualStudio.Code"/></Installation>
  <Dependencies/>
  <Assets>
    <Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json"/>
    <Asset Type="Microsoft.VisualStudio.Code.VSIXManifest" Path="extension.vsixmanifest"/>
  </Assets>
</PackageManifest>
"""
excluded = {OUT.name, pathlib.Path(__file__).name}
with zipfile.ZipFile(OUT, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
    archive.writestr("[Content_Types].xml", content_types)
    archive.writestr("extension.vsixmanifest", manifest)
    for file in sorted(ROOT.rglob("*")):
        if not file.is_file() or file.name in excluded or file.suffix.lower() == ".vsix":
            continue
        if any(part in {".git", "node_modules", "__pycache__"} for part in file.parts):
            continue
        archive.write(file, "extension/" + file.relative_to(ROOT).as_posix())
with zipfile.ZipFile(OUT) as archive:
    bad = archive.testzip()
    if bad:
        raise SystemExit(f"Corrupt VSIX member: {bad}")
    names = archive.namelist()
    if "extension/package.json" not in names or "extension/extension.js" not in names:
        raise SystemExit("VSIX is missing the extension manifest or activation entry point")
print(f"Created {OUT} ({OUT.stat().st_size:,} bytes)")
