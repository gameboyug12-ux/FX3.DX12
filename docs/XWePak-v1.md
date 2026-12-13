# XWePak v1 packaging

The standard-library-only `tools/xwepak.py` helper builds an installable ZIP64
container with an embedded inventory manifest. Every file has a byte length and
SHA-256 digest. Verification rejects missing/extra entries, unsafe relative
paths, duplicate paths and content mismatches.

## Commands (Python 3.9+)

```powershell
py -3 tools/xwepak.py pack .\GameContent .\dist\GameContent.xwepak
py -3 tools/xwepak.py verify .\dist\GameContent.xwepak
py -3 tools/xwepak.py list .\dist\GameContent.xwepak
py -3 tools/xwepak.py unpack .\dist\GameContent.xwepak .\install\GameContent
```

Create optical-media-sized volumes (example: 100,000,000,000 bytes each):

```powershell
py -3 tools/xwepak.py pack .\GameContent .\dist\GameContent.xwepak --split-size 100000000000
```

The resulting volumes are `GameContent.xwepak.part001`, `part002`, etc.
Pass `part001` to `verify`, `list`, or `unpack`; all consecutive parts must
be present. Volumes are raw consecutive slices of one ZIP64 stream, so they
must be concatenated transiently before ZIP inspection. The tool does this
automatically and streams in 8 MiB buffers.

## Format and release notes

- Container: ZIP64 with DEFLATE level 9 by default (levels 1–9 configurable); the manifest is
  `META-INF/xwepak-manifest.json`.
- Manifest: format/version, inventory, sizes and SHA-256 per asset.
- Symbolic links are skipped during packing; archive extraction rejects
  absolute paths, drive-qualified paths and traversal.
- Integrity hashes detect corruption but are **not signatures** and do not
  prove publisher identity. Production distribution should sign a detached
  manifest/package and validate the signature against a trusted key.
- Splitting by byte limit is not a guarantee that a package fits a disc:
  use the actual formatted media capacity and leave filesystem/authoring
  overhead. BDXL authoring, optical-disc detection, resume UI, delta patching,
  deduplication, install-state database and console-specific deployment are
  separate installer/platform work.
- This is an asset packaging CLI, not a full GUI installer. It does not modify
  the game executable or claim Xbox GDK/console packaging compatibility.

The package format is intentionally ZIP-compatible for inspection and recovery;
a future format revision can add authenticated metadata and solid-block
compression while preserving the v1 manifest semantics.
