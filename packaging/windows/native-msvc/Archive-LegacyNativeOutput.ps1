# Optional cleanup after a successful native NEPHALEM build.
[CmdletBinding(SupportsShouldProcess)]
param()
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$release = Join-Path $root 'x64\Release'
foreach ($required in @('Nephalem.sln', 'x64\Release\Launcher.exe', 'x64\Release\NephalemRuntime.exe')) {
    if (-not (Test-Path -LiteralPath (Join-Path $root $required) -PathType Leaf)) {
        throw "Build NEPHALEM successfully before archiving legacy outputs: missing $required"
    }
}
# Exact filenames only. Never recurse into output, saves, packages, or caches.
$backup = Join-Path $root ('out\legacy-output-' + [Guid]::NewGuid().ToString('N'))
foreach ($relative in @('SanctuaryPort.sln', 'x64\Release\Play-DiabloIII.cmd', 'x64\Release\sanctuary-play.exe', 'x64\Release\sanctuary-probe.exe', 'x64\Release\sanctuary-probe.pdb')) {
    $source = Join-Path $root $relative
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { continue }
    $dest = Join-Path $backup $relative
    if ($PSCmdlet.ShouldProcess($source, "Archive to $dest")) {
        New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
        Move-Item -LiteralPath $source -Destination $dest
        Write-Host "Archived: $relative -> $dest"
    }
}
