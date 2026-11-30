# NEPHALEM native Windows build

This is the existing MSVC/MASM production build workflow. It uses the native
CMake project, existing SDK preparation scripts and a separate Rust PKG importer.
The upstream Linux/MSYS2 packaging paths are not part of this workflow.

## Prerequisites

- Visual Studio 2026 Community (or compatible edition), Desktop development
  with C++, x64 MSVC tools, MASM and Windows SDK.
- Native CMake with the Visual Studio 18 2026 generator, Git and Python 3.12 x64.
- Native Vulkan SDK with `Bin/glslangValidator.exe`; `VULKAN_SDK` must point
  to that SDK in the current environment.
- Rust stable MSVC toolchain with `x86_64-pc-windows-msvc` target.
- A compatible shared MSVC x64 FFmpeg development SDK with `include`, `lib`
  and `bin` directories, including avformat, avcodec, avutil, swscale and
  swresample. A standalone ffmpeg.exe is not sufficient.

Use the same toolchain and SDK versions as the verified local build where
possible. The existing native build does not require GNU/MSYS2 tooling or
system-wide PATH modifications. A clean-machine build has not yet been verified.

## Initial source preparation (new checkout)

From the repository root, using native PowerShell with the prerequisites
available:

```powershell
git submodule update --init --recursive
rustup target add x86_64-pc-windows-msvc --toolchain stable
```

Restore the native dependency prefix using the existing direct SDK script.
Replace the example path with your own extracted FFmpeg development SDK:

```powershell
.\packaging\windows\native-msvc\Build-DirectNativeDependencies.ps1 -FFmpegPrefix 'C:\path\to\ffmpeg-sdk'
```

The script prepares versioned fmt, SDL3, robin-map, xxHash, Zycore and Zydis
sources with MSVC, stages Boost and VMA headers, and writes the SDK under
`out/native-direct/sdk`. It reports source revisions and the Boost archive
SHA-256; the reported archive hash is not automatically authenticated against
an expected digest. Use trusted SDK releases, verify their provenance and
checksums, and preserve third-party licenses. Do not mix GNU and MSVC SDK files.
An existing compatible dynamic MSVC x64 SDK prefix may be used instead.

Build the native importer **before** the initial production build, since
publication expects the importer executable:

```powershell
.\packaging\windows\native-msvc\Build-NativePkgImporter.ps1
.\packaging\windows\native-msvc\Build-Native.ps1 -GameBackend MSVC -NativeDependencyPrefix "$PWD\out\native-direct\sdk"
```

The initial build script configures `out/msvc-game`, builds its generated
CMake graph and runs its registered tests. Use the explicit native prefix
instead if you supplied your own compatible SDK. The optional `-SmokeGame`
argument also runs the native Vulkan smoke test. A successful smoke test is
not gameplay validation. This initial preparation is distinct from the routine
production-only Visual Studio build below.

## Routine production builds

Generate or regenerate the root solution after changing CMake or source lists:

```powershell
.\packaging\windows\native-msvc\Create-VisualStudioSolution.ps1 -Replace -Open
```

The script requires the initial local CMake cache. If a previously generated
workspace has moved, use `-Relocate -Replace` to regenerate safely rather than
editing absolute paths in generated project files.

Close Visual Studio, the running game and launcher, then run
`.\Rebuild-Nephalem.ps1` from the repository root. The full Release | x64
rebuild uses one project at a time and a shared 16-process compiler budget.
Use `-CompilerLimit 8` if memory is constrained. The production solution
contains only the production dependency closure; test projects remain
available in the original CMake solution. A paging file is not required by
the build script, but sufficient Windows commit headroom is still necessary.

The expected output is `x64/Release/Launcher.exe`,
`x64/Release/NephalemRuntime.exe` and the published native importer and runtime
DLLs. Publication verifies the runtime build marker and file integrity. Do not
use old executables after a failed build. Open `Launcher.exe` only after a
successful complete solution build.

See [the Visual Studio workflow](native-msvc/VISUAL-STUDIO.md).

## Optional FSR 3.1.6 and launcher resources

See [provider installation and configuration](native-msvc/VISUAL-STUDIO.md).
The optional AMD runtime DLL is installed locally after a successful Release build.
The launcher banner and multi-size icon are embedded from the checked-in resources;
no separate artwork files are needed at runtime. The v0.8.70 source and launcher milestone adds independent experimental XP, gold, damage and loot multipliers alongside four optional offline gameplay mods; native runtime restores full vertex-binding synchronization while retaining other v0.8.60 fixes.

## Local files and portability

The launcher uses repository-local Python scripts for game preparation. Supply
compatible owned game packages or extracted game data locally. The import cache
and active test saves reside under `out/`; settings and game data must not be
published to Git. Generated Visual Studio files, build outputs and native SDK
caches are local to the machine. Keep them during routine Clean Solution.

Do not run `git clean -fdx` or manually remove the entire `out/` directory.
The production output is not yet a validated standalone redistribution package.

The historical upstream Windows cross-compiler, MSYS2 package and Linux notes
remain available at the [original SanctuaryPort baseline](https://github.com/CaduGimenes/SanctuaryPort/tree/538d1beaa1f8d4e8a8f17c83f260dc5685f0cdf5).
