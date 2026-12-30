# Run after Setup.ps1 and TripCheck.ps1. Images stay under Saved.
[CmdletBinding()]
param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.7\Engine")
$ErrorActionPreference='Stop'
$log=Join-Path $PSScriptRoot 'Saved\Logs\OceanClip.log'
$started=[DateTime]::UtcNow
& "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game -TripTest -OceanClip -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
if ($LASTEXITCODE -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')) {
    throw "Unreal capture failed. Inspect $log"
}
if (!(Select-String -LiteralPath $log -Pattern 'Bow impact (1\.00|0\.[5-9])')) {
    throw 'No substantial impact in the storm shot'
}
foreach ($frame in 1..720) {
    $file=Get-Item -LiteralPath (Join-Path $PSScriptRoot ('Saved\Spectrum{0:000}.png' -f $frame))
    if ($file.LastWriteTimeUtc -lt $started) { throw "Stale frame $frame" }
}
& python "$PSScriptRoot\test_ocean.py" --clip
if ($LASTEXITCODE) { throw 'Ocean image comparison failed' }
