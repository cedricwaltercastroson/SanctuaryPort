# Sourced by the Windows build/run scripts: puts the MSYS2 CLANG64 toolchain first on PATH.
# MSYS2_ROOT overrides the default C:/msys64.
msys2_root=${MSYS2_ROOT:-/c/msys64}
# A Windows path may be supplied by PowerShell or Visual Studio.
if command -v cygpath >/dev/null 2>&1; then
    msys2_root=$(cygpath -u "$msys2_root")
    msys2_root=${msys2_root%/}
fi
if [[ -d $msys2_root/clang64/bin ]]; then
    export PATH="$msys2_root/clang64/bin:$msys2_root/usr/bin:$PATH"
    export MSYSTEM=CLANG64
fi
