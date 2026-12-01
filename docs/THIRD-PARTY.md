# Third-party notices

NEPHALEM derives from SanctuaryPort by Cadu Gimenes. See the [README credits](../README.md#credits)
and the original [SanctuaryPort repository](https://github.com/CaduGimenes/SanctuaryPort).
The project's [GPL-2.0 licence](../LICENSE) remains unchanged. Preserve upstream
copyright notices, vendored licence files and pinned submodule references; see
[.gitmodules](../.gitmodules) for dependency origins. The source release does not
relicense any third-party component.

## AMD FidelityFX

- Portable [FSR-Vulkan](https://github.com/FireBurn/FSR-Vulkan): retain its original
  licence and notices at the pinned revision.
- SDK 2.4.0 API headers in `gpu/third_party/amd-fsr-sdk-2.4.0/`: `api/include/ffx_api.h`,
  `api/include/ffx_api_types.h`, `api/include/vk/ffx_api_vk.h`, and
  `upscalers/include/ffx_upscale.h`. These files carry AMD's MIT permission and
  copyright notices; retain them in full.
- `amd_fidelityfx_upscaler_vk.dll` is separately obtained from AMD and installed
  locally by `Install-Fsr316.py`. Do not include the DLL or full SDK archive in
  the source release. The binary packager includes the exact pinned DLL when
  locally present, with the notice in `docs/licenses/AMD-FidelityFX-2.4.0.txt`;
  the SDK v2.4.0 license explicitly lists this file under its permissive terms.
  This does not clear other SDK components or other project dependencies.

Other dependencies retain their original licences, including shadPS4, Dear ImGui,
LibAtrac9, fonts and the native dependency SDKs. See the licence files in their
respective source trees. This notice supplements rather than replaces them.

## Project artwork and game content

The NEPHALEM launcher banner and spectral crest are project-specific generated
artwork, inspired by gothic fantasy. They are not official Blizzard assets or
an endorsement. README images are derived from the embedded launcher resources.
Diablo is a trademark of Blizzard Entertainment, Inc. The source release does not
include game packages, extracted game executables, proprietary game modules or keys.
Supply compatible game content locally. Audit existing inherited assets and their
provenance before public distribution; this notice is not a licence clearance for
all upstream material or a standalone binary distribution.
