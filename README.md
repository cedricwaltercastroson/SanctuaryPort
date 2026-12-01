<p align="center">
  <img src="docs/branding/nephalem-banner.png" alt="NEPHALEM gothic launcher banner" width="900">
</p>
<p align="center">
  <img src="docs/branding/nephalem-icon.png" alt="NEPHALEM spectral soulstone crest" width="96">
</p>

# NEPHALEM

**Diablo III: Reaper of Souls | Native Windows x64 | Vulkan**

Source and launcher milestone **v0.8.79** (optional offline gameplay mods and experimental XP, gold, damage and loot multipliers; executable-local game readiness, saves and prepared-image caching; native game runtime retains v0.8.70 vertex synchronization). This is an independent, unofficial
project derived from [SanctuaryPort](https://github.com/CaduGimenes/SanctuaryPort).
The original x86-64 game code runs on the host processor, a native runtime
implements PS4 system services, and the GPU core translates graphics commands
to Vulkan. The Windows production build uses MSVC/MASM.

## Supported configuration

| Component | Target |
| --- | --- |
| Game | Diablo III: Reaper of Souls – Ultimate Evil Edition (PS4), CUSA00242 |
| Application update | 01.47 (2.7.7) |
| Host | Windows x64, Vulkan-capable GPU |
| Toolchain | Visual Studio 2026, Release / x64 |
| Launcher | `x64/Release/Launcher.exe` |
| Runtime | `x64/Release/NephalemRuntime.exe` |

Local Windows testing has reached gameplay. Full campaign, add-on compatibility,
all GPU configurations, DPI behaviour and clean-machine reproducibility are not
established. Other title IDs and updates are outside NEPHALEM's current target.

## Features

- Native Win32 launcher with Reaper of Souls-inspired artwork, vertical navigation
  and an embedded application icon shared with the runtime.
- 44 game settings across Graphics, Performance, Overlay and Gameplay Mods, plus separate
  keyboard, mouse and controller bindings. Apply saves edited settings; Play
  applies staged edits. No interactive in-game settings menu.
- Automatic primary display aspect matching at startup, using the stock
  1920×1080 pixel budget adjusted to the monitor's aspect. Dynamic resolution
  is a separate gameplay setting; no manual base-resolution selector.
- Optional AMD FSR 3.1 temporal reconstruction: official 3.1.6 on supported
  NVIDIA configurations with the separately installed SDK DLL, or the portable
  3.1.4 fallback. FSR 1, FXAA, RCAS, anisotropic filtering and opt-in GTAO are
  also available; GTAO depends on compatible scene inputs.
- SDR brightness and gamma (50–200%), saturation (0–200%); all default to
  100%. These are colour controls, not an HDR upgrade.
- Signature-checked PC-distance gameplay camera, adjustable game frame rate
  (30–200 FPS target, not a performance guarantee), and VSync.
- F8 bindings legend, configurable passive performance HUD and screenshots.
  The HUD reports successful swapchain present rate and the actual upscaler
  provider when applicable.
- Native MSVC/MASM production solution and bounded parallel compiler workflow.

### Optional gameplay mods

The Gameplay Mods page exposes four existing upstream signature-checked patches:
movement speed +25%, automatic item pickup (excluding self-dropped items),
Kanai's Cube retains crafting materials (ingredients still required and input
items consumed), and unlock all difficulties through Torment XVI. Each defaults
to off, takes effect on next launch, and requires CUSA00242 update 01.47 and offline
play (LAN mode is rejected). If a requested signature fails, launch stops with a
reason in the log; disable that mod before retrying. Disabling a mod restores
normal code on next launch, not progress already earned. Back up saves first.
The independent XP, gold, damage, legendary chance, set weight, Ancient and Primal Ancient multipliers offer 1x (off), 2x, 3x, 5x, 10x, 25x, 50x, 100x, 250x, 500x and 1000x.
They require the exact audited ELF SHA-256. XP retains its two outer award redirects.
Gold scales positive currency-0 adjustments with reasons 1–4 only, before stock balance checks;
other currencies, negative adjustments and other transaction reasons are not multiplied.
Damage scales two existing player-indexed attribute reads after successful player lookup.
Pickup/reward coverage, special damage, pets and high multiplier behaviour require gameplay validation.
Legendary chance scales two audited positive probability rolls (clamped to 1.0); set weight scales eligible definitions in the audited pool A helper only. When both loot controls are enabled, set and other eligible weights use the ratio of the selected factors, normalized by the smaller factor (equal settings restore the stock relative weights, subject to the cap). Set-only behavior is unchanged. This is shared-pool balancing, not independent item generation; non-set entries need not be orange legendaries. All positive weights remain capped at 2,097,151 to protect the 1024-entry signed total. Other loot paths and actual drop rates remain unverified. Neither control guarantees an exact drop count multiplier.
Ancient and Primal Ancient scale the positive native quality probabilities (capped at 1.0), before item rank and affix generation. Primal remains conditional on the Ancient roll, valid item and player context. When the Primal multiplier exceeds 1x, the native player progression threshold comparison is bypassed only in the random Primal quality path; at 1x the original gate remains. Increasing Ancient can therefore increase total Primal drops even at stock Primal multiplier. Pre-existing inventory is not rewritten; full source coverage and gameplay remain unverified.
Use a disposable offline save for initial testing. The hook overflow guards do not guarantee downstream game arithmetic or save storage at extreme values.

DLSS 5 is a future integration target pending suitable developer SDK and Vulkan
support. It is not an implemented or selectable feature of this release.

## Build from source

Follow the [native Windows build instructions](packaging/windows/README.md) for
prerequisites, initial SDK provisioning, pinned submodules, Rust MSVC importer
and the first CMake build. The production path does not require MSYS2, MinGW,
Clang or Bash, and does not modify the system PATH.

After the initial native CMake cache exists, generate the production solution
from the repository root:

```powershell
.\packaging\windows\native-msvc\Create-VisualStudioSolution.ps1 -Replace -Open
```

Close Visual Studio, the game and the launcher. Rebuild Release / x64:

```powershell
.\Rebuild-Nephalem.ps1
```

The supplied workflow defaults to one project at a time, a shared 16-process
compiler budget and disabled MSBuild node reuse. Use `-CompilerLimit 8` if
memory is constrained. Only launch after successful build and publication.
See the [Visual Studio production workflow](packaging/windows/native-msvc/VISUAL-STUDIO.md)
for details. Tests remain separate from the production solution.

### Optional FSR 3.1.6

Obtain `FidelityFX-SDK-2.4.0.zip` from AMD's own distribution. After a successful
Release build, close the game and launcher and run:

```powershell
python .\packaging\windows\native-msvc\Install-Fsr316.py "$env:USERPROFILE\Downloads\FidelityFX-SDK-2.4.0.zip"
```

The installer checks the expected binary size and SHA-256, then installs
`amd_fidelityfx_upscaler_vk.dll` in `x64/Release`. The native publisher preserves
only the pinned optional DLL. Select **AMD FSR 3.1 (automatic version)** and
use the performance HUD's upscaler metric to verify which provider actually
runs. The DLL is not included in the repository or required for a build.
See the [native build and provider details](packaging/windows/native-msvc/VISUAL-STUDIO.md).

## Playing

Supply your own compatible game and update packages in a `CUSA00242` folder
at the repository root or beside `Launcher.exe`. Open `x64/Release/Launcher.exe`
and select the game folder if necessary. Keep the repository and its local
preparation environment available; this output is not a standalone installer.

Game data, import caches, saves, settings, generated projects and compiled
outputs are local files. Do not commit them. Do not delete `out/` or run
`git clean -fdx` as part of a clean build.

NEPHALEM is the port only. It does not distribute the game, game packages,
executables, keys or extracted game data. This project is not affiliated with
or endorsed by Blizzard Entertainment or Sony Interactive Entertainment.
Diablo is a trademark of Blizzard Entertainment, Inc.

## Source and maintenance

Publish source and pinned dependency references, not game content, machine-specific
build outputs, logs, imported game caches, saves, local settings or SDK binaries.
See the [publication checklist](docs/PUBLISHING.md) and [third-party notices](docs/THIRD-PARTY.md).
Historical upstream build paths and [technical notes](docs/DIABLO3.md) are retained
for reference; they are not current native launcher instructions. Knack and WipEout
patch XMLs are retained only as regression fixtures, not active game profiles.

## Credits

NEPHALEM derives from SanctuaryPort by Cadu Gimenes. The original project
credits the following contributors and projects:

- [knack_pc](https://github.com/AbdelmoumenDeghbouche/knack_pc) and
  [wipeout_pc](https://github.com/AbdelmoumenDeghbouche/wipeout_pc) by
  Abdelmoumen Deghbouche: native PS4 runtime foundation.
- [SpartanPort](https://github.com/FelipePrado0/SpartanPort) by Felipe Prado:
  upstream launcher foundation.
- [bbport](https://github.com/deadinside28/bloodborne_pc): native port approach.
- [shadPS4](https://github.com/shadps4-emu/shadPS4): video core and shader recompiler.
- [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg): PKG/PFS format knowledge.
- Fonts: Metamorphous, Cinzel and DejaVu, under their respective licenses.

## License

[GPL-2.0](LICENSE). Third-party code and assets retain their respective licenses.
The license covers the project's code, not Diablo III or its game assets.

### v0.8.60 selective upstream backports

- Vulkan swapchain acquire synchronization and Windows borderless handling.
- Adaptive GTAO depth-tile reuse and guarded indexed vertex uploads.
- Radial menu wheel bindings with configurable hold speed; existing mouse bindings take precedence during migration.

Based on SanctuaryPort commits `97a2ac32f415920e10b13a1addedd14ed1a90188` (Dove2137) and `73f9ec5050e6b3ebb0516b3a591cdc90dcd21131` (CaduGimenes). Native GPU testing remains required.
