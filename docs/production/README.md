# Production readiness documentation

**Current assessment: Experimental / pre-production. Not certified production-ready.**

This folder defines the evidence required before FX3.DX12 can be advertised as production-ready. It is deliberately evidence-driven: a feature being present in source does not mean it is integrated, tested, supported or release-qualified.

## Status vocabulary

- **Implemented** — code exists; no implication of integration or correctness.
- **Integrated** — connected to the intended runtime path.
- **Tested** — automated or reproducible tests exist and pass.
- **Validated** — results have been reviewed against stated acceptance criteria on named hardware/software.
- **Production-ready** — all applicable gates pass, failures are handled, support boundaries are documented, and release evidence is retained.

Do not promote a subsystem to a higher status without recorded evidence.

## Documents

- [Readiness matrix](PRODUCTION_READINESS.md)
- [Release gates](RELEASE_CRITERIA.md)
- [Release checklist](RELEASE_CHECKLIST.md)
- [Supported platforms](SUPPORTED_PLATFORMS.md)
- [Build and dependencies](BUILD_AND_DEPENDENCIES.md)
- [Testing strategy](TESTING_STRATEGY.md)
- [Performance and soak tests](PERFORMANCE_BENCHMARKS.md)
- [Security and input validation](SECURITY_AND_INPUT_VALIDATION.md)
- [Error handling and diagnostics](ERROR_HANDLING.md)
- [API and compatibility policy](API_STABILITY.md)
- [Known limitations](KNOWN_LIMITATIONS.md)

## Scope

These documents describe a qualification process and proposed gates. They do not claim that tests have already run. The Windows/MSVC/DXC/D3D12 build and hardware validation must be executed by maintainers and results recorded in CI or release artifacts.

## Current branch notes

The branch README documents the XWTX v1 RGBA8 asset path and spatial FXAA integration. It also explicitly states that Windows build/runtime image validation is pending. The editor's scene document workflow and DXR validation path are not yet a production scene renderer; persisted scene actors are not GPU mesh instances and edits do not rebuild BLAS/TLAS. See the repository README and relevant 0.5.7 docs.
