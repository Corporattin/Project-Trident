# Run after Setup.ps1 and TripCheck.ps1. Images stay under Saved.
[CmdletBinding()]
param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.7\Engine",[switch]$Exercise)
$ErrorActionPreference='Stop'
if($Exercise){
    $start=[DateTime]::UtcNow
    & "$PSScriptRoot\Acceptance.ps1" -Exercise
    foreach($i in 0..359){
        if((Get-Item ("$PSScriptRoot\Saved\U36_{0:0000}.png" -f $i)).LastWriteTimeUtc -lt $start){throw "Stale exercise frame $i"}
    }
    $encoder=python -c "import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())"
    & $encoder -loglevel error -y -framerate 12 -i "$PSScriptRoot\Saved\U36_%04d.png" -frames:v 360 -pix_fmt yuv420p -c:v libx264 -crf 16 -movflags +faststart "$PSScriptRoot\Saved\Trident-U36.mp4"
    if($LASTEXITCODE){throw "Encoding failed"}
    return
}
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
