#!/usr/bin/env python3
"""XWePak v1: deterministic-ish ZIP-based game asset package utility.

Commands:
  pack SOURCE OUTPUT.xwepak [--split-size BYTES]
  verify PACKAGE
  list PACKAGE
  unpack PACKAGE DESTINATION

Split packages are emitted as OUTPUT.xwepak.part001, part002, ... and are
reassembled transiently for verification/extraction. Python 3.9+; stdlib only.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import sys
import tempfile
import zipfile

FORMAT = "XWePak"
VERSION = 1
MANIFEST = "META-INF/xwepak-manifest.json"
CHUNK = 8 * 1024 * 1024


def digest_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(CHUNK), b""):
            h.update(block)
    return h.hexdigest()


def safe_rel(name: str) -> str:
    p = PurePosixPath(name.replace("\\", "/"))
    if p.is_absolute() or not p.parts or any(x in ("", ".", "..") for x in p.parts):
        raise ValueError(f"unsafe archive path: {name!r}")
    if ":" in p.parts[0]:
        raise ValueError(f"drive-qualified archive path rejected: {name!r}")
    return p.as_posix()


def enumerate_files(root: Path):
    root = root.resolve()
    for base, dirs, files in os.walk(root, followlinks=False):
        dirs[:] = sorted(d for d in dirs if not (Path(base) / d).is_symlink())
        for name in sorted(files):
            path = Path(base) / name
            if path.is_symlink() or not path.is_file():
                continue
            rel = safe_rel(path.relative_to(root).as_posix())
            yield rel, path


def write_package(source: Path, output: Path, compression_level: int = 9):
    entries = []
    files = list(enumerate_files(source))
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=compression_level, allowZip64=True) as z:
        for rel, path in files:
            entries.append({"path": rel, "size": path.stat().st_size, "sha256": digest_file(path)})
            z.write(path, rel)
        manifest = {
            "format": FORMAT, "version": VERSION, "hash": "SHA-256",
            "compression": f"DEFLATE-{compression_level}", "file_count": len(entries),
            "files": entries,
        }
        z.writestr(MANIFEST, json.dumps(manifest, sort_keys=True, separators=(",", ":")))


def split_file(path: Path, max_bytes: int):
    if max_bytes <= 0:
        raise ValueError("split size must be positive")
    if path.stat().st_size <= max_bytes:
        return [path]
    outputs = []
    with path.open("rb") as src:
        index = 1
        while True:
            part = Path(f"{path}.part{index:03d}")
            remaining = max_bytes
            wrote = False
            with part.open("wb") as dst:
                while remaining:
                    block = src.read(min(CHUNK, remaining))
                    if not block:
                        break
                    dst.write(block)
                    remaining -= len(block)
                    wrote = True
            if not wrote:
                part.unlink(missing_ok=True)
                break
            outputs.append(part)
            index += 1
    path.unlink()
    return outputs


def package_input(path: Path):
    if path.name.endswith(".part001"):
        prefix = str(path)[:-8]
        parts = []
        i = 1
        while True:
            p = Path(f"{prefix}.part{i:03d}")
            if not p.exists():
                break
            parts.append(p)
            i += 1
        if not parts:
            raise FileNotFoundError("no package volume parts found")
        return parts
    return [path]


def assembled(path: Path, tempdir: Path):
    parts = package_input(path)
    if len(parts) == 1:
        return parts[0], False
    target = tempdir / "reassembled.xwepak"
    with target.open("wb") as out:
        for part in parts:
            with part.open("rb") as src:
                shutil.copyfileobj(src, out, CHUNK)
    return target, True


def read_manifest(z: zipfile.ZipFile):
    try:
        raw = z.read(MANIFEST)
        data = json.loads(raw.decode("utf-8"))
    except (KeyError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ValueError("missing or invalid XWePak manifest") from exc
    if data.get("format") != FORMAT or data.get("version") != VERSION:
        raise ValueError("unsupported package format/version")
    if not isinstance(data.get("files"), list):
        raise ValueError("manifest files must be an array")
    return data


def verify(path: Path):
    with tempfile.TemporaryDirectory(prefix="xwepak-") as td:
        package, _ = assembled(path, Path(td))
        with zipfile.ZipFile(package, "r") as z:
            manifest = read_manifest(z)
            seen = set()
            for item in manifest["files"]:
                rel = safe_rel(item["path"])
                if rel in seen or rel == MANIFEST:
                    raise ValueError(f"duplicate/reserved manifest path: {rel}")
                seen.add(rel)
                info = z.getinfo(rel)
                if info.file_size != int(item["size"]):
                    raise ValueError(f"size mismatch: {rel}")
                h = hashlib.sha256()
                with z.open(info) as src:
                    for block in iter(lambda: src.read(CHUNK), b""):
                        h.update(block)
                if h.hexdigest() != item["sha256"]:
                    raise ValueError(f"SHA-256 mismatch: {rel}")
            actual = {i.filename for i in z.infolist() if i.filename != MANIFEST}
            if actual != seen:
                raise ValueError("archive contents differ from signed-off manifest inventory")
            return manifest


def unpack(path: Path, destination: Path):
    verify(path)  # validate all hashes and paths before writing any destination files
    destination.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="xwepak-") as td:
        package, _ = assembled(path, Path(td))
        with zipfile.ZipFile(package, "r") as z:
            manifest = read_manifest(z)
            root = destination.resolve()
            for item in manifest["files"]:
                rel = safe_rel(item["path"])
                target = (root / Path(*PurePosixPath(rel).parts)).resolve()
                if root not in target.parents:
                    raise ValueError(f"path escapes destination: {rel}")
                target.parent.mkdir(parents=True, exist_ok=True)
                with z.open(rel) as src, target.open("wb") as dst:
                    shutil.copyfileobj(src, dst, CHUNK)
    verify(path)


def main(argv=None):
    parser = argparse.ArgumentParser(description="XWePak v1 package, verify, list and extract tool")
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("pack")
    p.add_argument("source", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--split-size", type=int, default=0, help="maximum bytes per volume; 0 disables splitting")\n    p.add_argument("--compression-level", type=int, choices=range(1, 10), default=9, help="DEFLATE level 1 (fast) to 9 (smaller, slower); default 9")
    for cmd in ("verify", "list"):
        q = sub.add_parser(cmd); q.add_argument("package", type=Path)
    u = sub.add_parser("unpack"); u.add_argument("package", type=Path); u.add_argument("destination", type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == "pack":
            if not args.source.is_dir():
                raise ValueError("source must be a directory")
            args.output.parent.mkdir(parents=True, exist_ok=True)
            write_package(args.source, args.output, args.compression_level)
            parts = split_file(args.output, args.split_size) if args.split_size else [args.output]
            print(f"Created {len(parts)} volume(s):")
            for part in parts: print(f"  {part} ({part.stat().st_size} bytes)")
        elif args.command == "verify":
            m = verify(args.package); print(f"OK: {m['file_count']} files; SHA-256 verified")
        elif args.command == "list":
            m = verify(args.package)
            for f in m["files"]: print(f"{f['size']:>12}  {f['sha256']}  {f['path']}")
            print(f"Total: {sum(f['size'] for f in m['files'])} bytes")
        else:
            unpack(args.package, args.destination)
            print(f"Extracted to {args.destination}")
        return 0
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
        print(f"xwepak: error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
