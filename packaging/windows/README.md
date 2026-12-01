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
no separate artwork files are needed at runtime. The v0.8.79 source and launcher milestone adds independent experimental XP, gold, damage and loot multipliers alongside seven optional offline gameplay mods; native runtime restores full vertex-binding synchronization while retaining other v0.8.60 fixes.

God Mode is an offline, default-off experimental patch for the exact audited
CUSA00242 01.47 executable. It locks live local player Hitpoints_Cur writes to Hitpoints_Max_Total at the
actor float-attribute and dedicated health setter entries. Native player-index
resolution uses the original membership predicate internally. Invalid maxima,
dead/uninitialized actors and other attributes/actors retain original writes.
This replaces the failed single queued-delta hook.
Coverage of other damage paths, hit effects, and actual gameplay is unverified;
use a softcore test character. Disable the option and relaunch to restore stock
combat. Existing gameplay multipliers and Log Mode remain independent.
Ancient and Primal Ancient multipliers scale the native quality rolls on eligible new items, with the conditional Ancient roll and valid item/player context preserved. Primal above 1x bypasses the native player progression threshold at the random Primal roll; it does not alter progression attributes or unlock rewards. Both default to 1x. Actual source coverage requires gameplay testing.

Unlimited Resources locks the dedicated current-resource write to the indexed dynamic maximum for live player actors. Free Kadala zeros the native currency-1 item price branch, including the audited price display, affordability and deduction paths; other Blood Shard item uses of that branch may also be affected. Both are independent, default-off, exact-build offline candidates. Actual skill and vendor coverage requires in-game testing.

## Local files and portability

Keep the published executables, DLLs and `Support/` together. Drop an owned
CUSA00242 01.47 extracted game folder (or a folder containing owned base/update
PKGs) beside `Launcher.exe`, or in `Game/`. Select Play; no paths need to be
saved. A separate extracted `CUSA00242-UPDATE` sibling is detected when required.
The Home page reports detection only; Play validates metadata and executable.

All active native-launch data is beside the executable:

- `UserData/`: saves, profiles and save backups; back up this folder.
- `sanctuary.ini` and `Config/Controls.ini`: settings.
- `Game/Imports/`: completed local PKG imports; content-identified and reusable
  after relocation, or after rebuilding the importer (schema 2).
- `Cache/`: prepared executable images, patch output and GPU cache.
- `Logs/`: opt-in launcher diagnostics. Settings > Enable Log Mode is off by
  default; no new launcher or display-matching log is written while disabled.
  Earlier logs are retained. GPU logging is skipped before message formatting
  and mutex acquisition. Raw runtime console messages are discarded through
  NUL; crash notifications, cache, saves and overlay settings remain independent.

Legacy `out/msvc-game/test-user` is copied to `UserData` on first launch only
if there is a single source and no destination. The original is retained.
Existing local user data wins; multiple legacy sources require an explicit
choice. Legacy settings are copied only if local settings are absent.
A self-consistent legacy manifest with exactly matching package metadata can be
copied after game-layout and executable validation, even if the importer was
rebuilt. V1 did not record source content hashes; this does not prove all assets
are identical to the packages. Changed source metadata still requires a fresh
import. Schema-2 imports can be reused after a package rename by content hash;
when launching an existing local import its recorded DLC remains available.
If no local game or portable import is detected, Play also checks the legacy
`out/native-pkg/imports` directories. A single valid completed legacy import
can be copied without its original PKGs. Schema 3 records only descriptive
package metadata and a legacy-manifest fingerprint, not source paths or
invented source content hashes. Multiple candidates require selecting one;
invalid imports are skipped, originals are kept, and no game content is merged.
`--check` validates without copying. An explicitly selected new PKG set still
requires a new import if its identity cannot be proven.
Package verification reads the source packages; prepared-image validation
hashes inputs and outputs. Graphics/gameplay patches are rebuilt each launch.
Never remove `UserData` during upgrades. Keep `Game/` and `Config/` too.
Release builds automatically stage pinned Windows x64 CPython 3.14.10 from
python.org (SHA-256 verified; builder cache `out/portable-dependencies/`). The
builder needs internet access only for the first download, or can carry the
checksum-verified archive in `out/portable-dependencies/` between builds. Existing mismatched
Python folders are retained under `python.previous-*`. No player-side Python
installation or PATH modification is needed. The Release publish step assembles
`dist/NEPHALEM_v0.8.79_Windows_x64.zip` from the validated native DLL closure,
app-local Visual Studio x64 redistributable CRT, native importer, pinned Python
and an explicit preparation-file allowlist. It excludes game data, saves, logs,
configs, caches and debug symbols. The pinned AMD SDK 2.4.0 Vulkan upscaler DLL
is included when already installed and hash-verified, with its license notice;
otherwise the existing portable FSR provider remains available. The release
includes a SHA-256 inventory for its application payload.
Run `Rebuild-Nephalem.ps1`; on the first upgrade it regenerates the production
solution and retains a copy of the previous generated solution under `out/`.
Visual Studio Clean Solution removes the current generated Release ZIP through
`Directory.Build.targets`; older archives, game files, saves and cached dependencies
are retained. Release staging invalidates an old ZIP before validation, and publishes
its replacement only after successful assembly. If a normal Build fails before
staging starts, an earlier successful ZIP can still exist; use Clean Solution first
when verifying a fresh build. Reopen Visual Studio after adding the clean hook.
If the importer is absent the builder builds it. Close Visual Studio and the
game before rebuilding.
The ZIP is a local test artifact, not cleared for redistribution. Review all
third-party licenses and corresponding-source obligations before public release.
Extract it to a new writable directory, copy the owned compatible game folder
next to Launcher.exe and launch. For an upgrade retain UserData, Game and Config.
Windows 10/11 x64, a compatible GPU driver and CPU remain required. Clean-VM
execution, actual gameplay, and redistribution compliance remain unverified.
Do not publish game content, caches or user data, or run `git clean -fdx`.

The historical upstream Windows cross-compiler, MSYS2 package and Linux notes
remain available at the [original SanctuaryPort baseline](https://github.com/CaduGimenes/SanctuaryPort/tree/538d1beaa1f8d4e8a8f17c83f260dc5685f0cdf5).
