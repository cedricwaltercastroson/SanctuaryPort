#!/usr/bin/env bash
# Builds dist/SanctuaryPort-windows/ and dist/SanctuaryPort-windows.zip: SanctuaryPort.exe (the
# Rust launcher), "Play SanctuaryPort.exe", bin/ (sanctuary-probe.exe and the DLLs it loads),
# python/ (python.org's embeddable Python with Pillow and iced-x86, which runs run.py: players
# install nothing), run.py, scripts/, patches/, assets/ and launcher/.
#
# From Linux: cross-compiles first (packaging/windows/cross-build.sh) and needs the Rust target
# x86_64-pc-windows-gnu (rustup target add x86_64-pc-windows-gnu) and x86_64-w64-mingw32-gcc.
# From an MSYS2 CLANG64 shell: after `bash build.sh`, with cargo on PATH.
set -euo pipefail
cd -- "$(dirname -- "$0")/../.."
name=SanctuaryPort-windows

case $(uname -s) in
MINGW*|MSYS*)
    source ./msys2-env.sh
    exes=${SANCTUARY_WINDOWS_BUILD_DIR:-out}
    [[ -f $exes/sanctuary-probe.exe && -f $exes/sanctuary-gpu-capabilities.exe && -f $exes/sanctuary-play.exe ]] ||
        { echo 'Build first: bash build.sh' >&2; exit 1; }
    dlls=$msys2_root/clang64/bin
    if [[ -n ${SANCTUARY_WINDOWS_LAUNCHER:-} ]]; then
        # Explicit prebuilt launcher supplied by the Visual Studio/MSVC workflow.
        launcher=$SANCTUARY_WINDOWS_LAUNCHER
        [[ -f $launcher ]] || { echo "Missing prebuilt launcher: $launcher" >&2; exit 1; }
    else
        (cd launcher-rust && cargo build --release)
        launcher=launcher-rust/target/release/sanctuaryport-launcher.exe
    fi
    ;;
*)
    bash packaging/windows/cross-build.sh
    exes=out/win/build
    dlls=out/win/root/clang64/bin
    # The builder's home folder stays out of the launcher's panic paths.
    CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER=${CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER:-x86_64-w64-mingw32-gcc} \
    CARGO_TARGET_X86_64_PC_WINDOWS_GNU_RUSTFLAGS="--remap-path-prefix=$HOME=~" \
        bash -c "cd launcher-rust && cargo build --release --target x86_64-pc-windows-gnu"
    launcher=launcher-rust/target/x86_64-pc-windows-gnu/release/sanctuaryport-launcher.exe
    ;;
esac

# The package is assembled in a fresh staging folder and zipped from there; dist/$name (a
# playable copy that may hold saves and settings) is only refreshed afterwards.
play_exe=${SANCTUARY_WINDOWS_PLAY_EXE:-$exes/sanctuary-play.exe}
[[ -f $play_exe ]] || { echo "Missing shortcut executable: $play_exe" >&2; exit 1; }
# The opt-in Visual Studio build writes to a separate directory and NEVER refreshes an
# existing playable tree or removes existing saves. Default upstream packaging is unchanged.
if [[ -n ${SANCTUARY_WINDOWS_PACKAGE_OUTPUT:-} ]]; then
    package_output=$SANCTUARY_WINDOWS_PACKAGE_OUTPUT
    mkdir -p -- "$package_output"
    stage=$(mktemp -d "$package_output/.stage.XXXXXX")
    trap 'rm -rf -- "$stage"' EXIT
else
    package_output=dist
    stage=out/stage
    rm -rf -- "$stage"
fi
dest=$stage/$name
mkdir -p "$dest/bin"
llvm-strip -o "$dest/SanctuaryPort.exe" "$launcher"
llvm-strip -o "$dest/Play SanctuaryPort.exe" "$play_exe"
# The executables without debug information (the build folder keeps the symbols).
for exe in sanctuary-probe.exe sanctuary-gpu-capabilities.exe; do
    llvm-strip --strip-debug -o "$dest/bin/$exe" "$exes/$exe"
done
# Every DLL the executables load from the CLANG64 tree (SDL3, FFmpeg, Vulkan loader...), found
# through their import tables, recursively.
declare -A seen
queue=("$dest/bin/sanctuary-probe.exe" "$dest/bin/sanctuary-gpu-capabilities.exe")
while ((${#queue[@]})); do
    file=${queue[0]}
    queue=("${queue[@]:1}")
    imports=$(llvm-objdump -p "$file" | awk '/DLL Name:/ {print $3}')
    while read -r dll; do
        [[ -n $dll ]] || continue
        key=${dll,,}
        [[ -n ${seen[$key]:-} ]] && continue
        seen[$key]=1
        found=$(find "$dlls" -maxdepth 1 -iname "$dll" -print -quit)
        if [[ -n $found ]]; then
            cp "$found" "$dest/bin/"
            queue+=("$found")
        fi
    done <<< "$imports"
done
python3 -I packaging/windows/fetch_python.py out/win/cache "$dest/python"
mkdir -p "$dest/launcher" "$dest/assets"
cp launcher/sanctuaryport.png launcher/sanctuary.png launcher/sanctuary.ico launcher/Cinzel-Black.ttf \
    launcher/OFL-Cinzel.txt "$dest/launcher/"
# The launcher's embedded Alegreya fonts (OFL): their licence goes with them.
cp launcher-rust/assets/OFL-AlegreyaSC.txt launcher-rust/assets/OFL-AlegreyaSans.txt "$dest/launcher/"
cp -r assets/glyphs assets/trophies assets/cosmetics "$dest/assets/"
cp -r scripts patches "$dest/"
cp run.py LICENSE README.md COMO_JOGAR.md packaging/windows/README-Windows.txt "$dest/"
# RecompLauncher reads this next to the executable.
cp recomplauncher.json "$dest/"
if [[ -n ${SANCTUARY_WINDOWS_BACKEND_LABEL:-} ]]; then
    printf '%s\n' "$SANCTUARY_WINDOWS_BACKEND_LABEL" > "$dest/BUILD-BACKEND.txt"
fi
find "$dest" -name __pycache__ -prune -exec rm -r {} +
# No game files and nothing a player made (saves, shader caches built from the game's shaders,
# settings, logs) may ship: stop when one is found.
forbidden=$(find "$dest" \( -iname eboot.bin -o -iname sce_module -o -iname sce_sys -o -iname savedata \
    -o -iname user -o -iname cache -o -iname '*.log' -o -iname sanctuary.ini -o -iname settings.json \
    -o -iname mods.json -o -iname patches.json -o -iname fsr4_shaders -o -iname 'nvngx_dlss*.dll' \
    -o -iname '*.spv' -o -iname '*.pkg' -o -iname '*.sprx' -o -iname '*.prx' \) -print)
if [[ -n $forbidden ]]; then
    echo "Package holds files that must not ship:" >&2
    echo "$forbidden" >&2
    exit 1
fi
mkdir -p "$package_output"
# Write to the fresh staging area before publishing the archive; failure leaves the previous ZIP intact.
python3 -I - "$stage" "$name" "$stage/$name.zip" <<'EOF'
import sys, zipfile
from pathlib import Path
stage, name, out = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
    for path in sorted((stage / name).rglob('*')):
        archive.write(path, path.relative_to(stage))
EOF
mv -f -- "$stage/$name.zip" "$package_output/$name.zip"
if [[ -n ${SANCTUARY_WINDOWS_PACKAGE_OUTPUT:-} ]]; then
    echo "Package: $package_output/$name.zip (existing playable trees left untouched)"
    exit 0
fi

# Refresh dist/$name, keeping what players create there (saves, settings, mods).
play=dist/$name
mkdir -p "$play"
find "$play" -mindepth 1 -maxdepth 1 ! -name user ! -name mods ! -name sanctuary.ini \
    ! -name settings.json ! -name mods.json ! -name patches.json -exec rm -rf {} +
cp -r "$dest/." "$play/"
du -sh "$dest" "dist/$name.zip"
