# Security and input validation

FX3.DX12 consumes scene and asset files and invokes compiler/conversion tooling. Treat external inputs as untrusted.

## Threat boundaries

- Scene documents and mesh/texture inputs may be malformed or hostile.
- CLI paths may contain traversal, unusual Unicode, very long names or symlink/reparse-point behavior.
- Dimensions/counts can cause integer overflow, excessive allocation or GPU resource exhaustion.
- External tools and downloaded dependencies can introduce supply-chain risk.

## Required controls

- Validate magic, version, header size, payload length and endianness.
- Use checked arithmetic for products/sums (dimensions × channels × bytes, offsets + lengths).
- Enforce documented maximum dimensions, file sizes, vertex/index counts and mip counts before allocation.
- Reject truncated files, trailing data when disallowed, invalid indices, NaN/Inf transforms and unsupported encodings.
- Validate file paths and output destinations; avoid unintended overwrite and path escape.
- Avoid shell command concatenation with user-controlled paths; use argument arrays/process APIs.
- Keep parser errors descriptive without leaking secrets or sensitive local paths into telemetry.
- Ensure failure cleanup releases CPU/GPU resources and leaves no partially trusted object.
- Review third-party licenses, versions and binary provenance.

## Fuzzing corpus

Include valid minimal/large files plus:
- zero and maximal dimensions;
- integer-overflow boundary values;
- truncated header/payload;
- invalid magic/version/enum;
- overlapping or out-of-range offsets;
- inconsistent mip sizes;
- invalid UTF-8/JSON where applicable;
- malformed mesh indices and non-finite numeric values.

Run fuzzers under available sanitizers and preserve crashes as regression tests.

## Security disclosure

Publish a contact and supported-version policy before claiming production support. Until one is established, report issues privately through the repository owner rather than embedding exploit details in public issue titles.
