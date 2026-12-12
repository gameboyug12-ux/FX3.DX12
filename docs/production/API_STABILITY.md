# API and ABI stability policy

Until a stable release is declared, public API and ABI are **experimental** and may change between minor versions.

## Before stable

- Mark experimental headers and interfaces clearly.
- Document ownership, threading, lifetime and error semantics.
- Avoid exposing compiler/STL-specific types across DLL boundaries.
- Prefer opaque handles and versioned structs for the C ABI.
- Add ABI smoke tests for load/create/use/destroy and invalid inputs.

## Stable contract

A future stable contract should specify:
- semantic versioning and compatibility rules;
- supported compiler/toolset and architecture;
- ABI version and struct-size/version negotiation;
- ownership and allocator rules;
- thread-safety and callback behavior;
- deprecation window and migration notes;
- binary compatibility test matrix.

## Breaking changes

Breaking changes require a major version or explicit pre-1.0 policy, changelog entry, migration guide and updated tests. Do not imply binary compatibility merely because source code still compiles.
