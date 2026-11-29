# NEPHALEM native Visual Studio 2026 production solution

Use native Visual Studio 2026 MSVC/MASM x64, Windows SDK, CMake, Git, Python,
Vulkan SDK and the compatible native dependency prefix. For initial SDK
provisioning, see the direct native dependency provisioning section of
[the Windows build notes](../README.md). The Rust PKG importer uses the
`x86_64-pc-windows-msvc` target and the existing Cargo lockfile.

Once the native production CMake cache exists, run from the repository root:

```powershell
.\packaging\windows\native-msvc\Create-VisualStudioSolution.ps1 -Replace -Open
```

Close Visual Studio, the game and launcher before a full rebuild:

```powershell
.\Rebuild-Nephalem.ps1
```

The script selects x64 MSBuild and compiler tools, Release | x64, `/t:Rebuild`,
`/m:1`, a shared 16-process compiler pool and `/nr:false`. On memory-constrained
systems use `.\Rebuild-Nephalem.ps1 -CompilerLimit 8`. Errors are recorded in
`BuildErrors.log`. The repository-level compiler limit also defaults to 16
for IDE builds; to reproduce the sequential policy inside Visual Studio,
set maximum parallel project builds to 1 in Tools > Options > Projects and
Solutions > Build and Run, then use Rebuild Solution. The script does not
alter IDE-wide settings, paging configuration, PATH or optimisation flags.
The generated solution includes the complete production dependency closure,
including the renderer and runtime publication target. Regression targets
remain available separately in the generated CMake solution.

Launch `x64/Release/Launcher.exe` after a successful build. The runtime is
linked directly to `x64/Release/NephalemRuntime.exe`. Do not launch a previous
runtime if compilation or publication fails. The launcher still uses Python
for content preparation; the Rust importer is distinct from the retired Rust
GUI launcher. Supply your own compatible game packages locally.

Regenerate the solution after CMake or source-list changes. Generated `.sln`,
`.vcxproj`, SDK caches and user debugging settings are machine-local; commit
source, build scripts and pinned dependency references instead. Keep `out/`
and game/save folders intact during cleaning. Never use `git clean -fdx`.
The original upstream build scripts are not part of this production solution.

The native CMake projects use NEPHALEM target names. After a target rename,
close Visual Studio and regenerate `Nephalem.sln` before cleaning and building.
Legacy ABI/configuration names, the upstream fallback build and the internal
ATRAC9 DLL filename are intentionally preserved for compatibility.

## Display aspect matching

Native Windows NEPHALEM always matches the primary display aspect. Each startup,
including an in-game restart, queries the current primary desktop mode in physical
pixels and selects an exact matching game render aspect within the requested pixel
budget. Old match_display=0 and manual render_resolution values are ignored. The
stock 1920x1080 pixel budget is fixed; matching derives from it every launch.
There is no manual render-resolution control. Recovery restores other startup
settings, not the display aspect. If Windows and the launcher both fail to detect
the desktop, the last measured desktop is used (logged as cached). With no valid
measurement, or an unsupported aspect, startup stops rather than silently using
16:9. Every non-stock guest patch must pass verification. See out/display_matching.log
for the source, desktop, selected render size, recovery and guest patch result.
Use borderless or fullscreen display mode. This is startup matching, not live resize;
windows of a different aspect and fixed-aspect cinematics may still have bars.

## PC-distance gameplay camera

Native Windows Diablo III 1.47 defaults to the existing signature-checked
PC Camera Zoom patch. Its 18-unit view dolly approximates the PC default
camera distance without replacing the console observers or follow logic.
This is independent of automatic aspect matching. The camera pitch and wide
observer distances are not replaced; non-gameplay views are excluded by the
existing direction checks. Set `pc_camera_zoom=0` in the root `sanctuary.ini`
and restart to opt out, or `pc_camera_zoom=1` to explicitly opt in. Launch
output reports whether the camera patch applied or was skipped. An unmatched
signature keeps the original camera.

## Native game configuration

Graphics, Performance and Overlay tabs edit the same root `sanctuary.ini` as
the game; the legacy `gow3.ini` is used if present until run.py migrates it.
Apply saves edited settings; Play also applies staged edits. Revert unsaved
reloads the current file after confirmation. Reset tab defaults or Reset all
defaults stages explicit defaults; Apply saves them. Custom controls and saves
are unaffected. Numeric settings use sliders with visible values.
Controls and launcher behaviour remain in Config/Controls.ini. Editing is
disabled during a game session; after exit the launcher reloads the INI.
The interactive settings menu and its Insert/R3+L2 shortcut have been retired.
Use the launcher for all 34 settings before Play. F8, screenshots, performance HUD,
loading indicators and game dialogs retain the shared drawing backend.

Diablo III's game frame rate and VSync use `frame_rate` and `vertical_sync`,
not the generic menu's hidden `fps_limit` and `vsync`. The profile's hidden
engine rate and GPU readback overrides are not offered. Render resolution is automatic and fixed to the stock pixel budget adjusted
to display aspect; legacy manual settings are ignored on normal startup.
Existing recovery state is preserved; resolve pending recovery before
changing the background shader option.

## Performance HUD (native Windows)

The Overlay page owns the HUD settings in the root `sanctuary.ini`. Apply and Play
verify writes; the launcher refreshes untouched values while idle and on focus/tab
changes. Pending edits are retained and same-key external edits are rejected on Apply.
The presenter draws the passive HUD without an interactive settings menu,
using the same Vulkan/ImGui drawing backend as the F8 control legend. FPS and frame
time come from successful swapchain presents (not the configured frame limit).
The runtime preserves launcher-owned HUD keys when saving other settings. F8
continues to toggle only the bindings legend. GPU/CPU/RAM/VRAM retain the existing
measurement providers and show n/a when unavailable. The launch log includes loaded
HUD configuration and a first-draw message.

## Optional AMD FSR 3.1.6

The existing `temporal_aa=fsr3` choice prefers the official SDK 2.4.0
Vulkan upscaler on NVIDIA GPUs when the locally installed DLL and required
logical device features are available. It enumerates the providers and
explicitly verifies version 3.1.6 after context creation; it never selects FSR 4
implicitly. The portable FSR 3.1.4 backend is unchanged and remains the fallback
if the official context cannot be created. Verify the active FSR provider using the performance HUD.
The official DLL is not bundled; use AMD's own distribution for personal use.
Close the game and launcher, rebuild Release, then run from the project root:

```powershell
python .\packaging\windows\native-msvc\Install-Fsr316.py "$env:USERPROFILE\Downloads\FidelityFX-SDK-2.4.0.zip"
```

Enable AMD FSR 3.1 and the performance HUD (including its upscaler metric) in the
launcher. The HUD reports 3.1.6 only after a successful official dispatch;
3.1.4 identifies the portable dispatch. A failed dispatch is not replayed on
an already-recorded command buffer. Remove `x64/Release/amd_fidelityfx_upscaler_vk.dll`
with the game closed (or set `NEPHALEM_FSR316=0` before launching) to restore
3.1.4 on the next run. FSR 1, FSR 4, DLSS bridge, frame generation and automatic
render sizing are not modified. AMD SDK source headers are included under their
original MIT notices; the SDK DLL is subject to AMD's binary license. Do not
redistribute a combined build without reviewing the applicable licenses.

### FSR runtime publishing and integrity verification

The native publisher preserves the optional locally installed FSR 3.1.6 DLL
only if its SHA-256 matches the pinned SDK 2.4.0 binary. The DLL is not required
for a build, and unrelated unexpected DLLs remain rejected. This packaging-only
correction retains the v0.8.52 executable build marker. To retry staging after
a successful compile/link, use:

```powershell
cmake --build .\out\msvc-game --config Release --target nephalem-native-stage
```

## SDR colour controls (v0.8.55)

Graphics now includes Brightness (50–200%), Gamma (50–200%) and Colour
saturation (0–200%). All default to 100%, which bypasses the extra colour
math. Apply or Play saves the launcher selections. Higher gamma lifts
shadows; higher brightness lifts midtones without clipping white. The
adjustment runs in the existing SDR post-process after upscaling, before
the passive presenter HUD. It also affects the game's own composited UI.
It does not enable HDR or change the Windows HDR state, and is bypassed
for native HDR content. Reset tab defaults restores neutral values.


## Reaper of Souls launcher

The native Win32 launcher includes gothic artwork, vertical navigation,
custom controls and embedded NEPHALEM application icons.

Both Launcher.exe and NephalemRuntime.exe contain the application icon.
No external artwork or additional UI framework is required.

Source release: v0.8.59.
Launcher and runtime version: v0.8.58.

See ../../../docs/THIRD-PARTY.md for third-party attribution
and ../../../docs/PUBLISHING.md for publication requirements.