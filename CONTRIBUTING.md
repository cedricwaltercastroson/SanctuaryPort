# Contributing to NEPHALEM

NEPHALEM is derived from SanctuaryPort. The current production target is native
Windows x64 (MSVC/MASM, Vulkan), with Diablo III CUSA00242 update 01.47 (2.7.7).
The verified local Git source is the development baseline.

## No game files

The repository contains the port only. Do not commit or attach game packages,
executables, extracted game assets, console keys or firmware, saves, generated
shader caches, or links to unauthorized game downloads. Report issues using
sanitized logs, screenshots and reproduction steps. Keep third-party licenses
and upstream attribution intact.

## Changes and verification

- Keep patches focused and preserve working production behavior.
- Follow the existing [Windows build instructions](packaging/windows/README.md).
- Close the game and launcher, generate the solution if required, then use
  Release | x64, Clean Solution and Build Solution for production verification.
- Run relevant regression tests separately; do not include test executables in
  the production solution or publish unverified builds.
- Record the source revision, toolchain, GPU, build outcome and actual tests.
  Distinguish compilation, smoke testing and gameplay testing.
- Keep generated projects, compiled outputs, SDK caches and local data out of
  Git. Do not delete the entire `out/` directory to clean a build.

Contributions are licensed under the project's [GPL-2.0](LICENSE); third-party
material retains its respective licenses.

## Source layout

| Path | Purpose |
|---|---|
| `src/` | Native runtime and guest ABI |
| `gpu/` | Vulkan renderer and GPU dependencies |
| `packaging/windows/native-msvc/` | Production launcher and build scripts |
| `launcher-rust/` | Shared Rust crate and native PKG importer; upstream GUI retained for reference |
| `scripts/`, `run.py` | Game preparation and launch |
| `tests/` | Separate regression sources |
| `docs/` | Technical notes |
