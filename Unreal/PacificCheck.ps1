[CmdletBinding()]
param([switch]$Film,[switch]$Local,[int]$Width=1280,[int]$Height=800)
$ErrorActionPreference='Stop'
$mode=if($Local){'LocalTest'}elseif($Film){'PacificFilm'}else{'PacificTest'}
$log=Join-Path $PSScriptRoot "Saved/Logs/$mode.log"
$editor="$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$start=[DateTime]::UtcNow
$process=Start-Process -FilePath $editor -ArgumentList @("`"$PSScriptRoot\Trident.uproject`"",'-game',"-$mode",'-NoLiveCoding','-NoP4','-unattended','-NoSound','-NoSplash','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoScreenMessages',"-abslog=`"$log`"") -PassThru -WindowStyle Hidden
if(!$process.WaitForExit(480000)){ $process.Kill(); throw 'Survey timed out' }
$marker=if($Local){'ORRA local passed'}elseif($Film){'ORRA film passed'}else{'ORRA survey passed'}
if($process.ExitCode -or (Get-Item $log).LastWriteTimeUtc -lt $start -or
    !(Select-String -LiteralPath $log -SimpleMatch $marker) -or
    (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:')){throw "Check $log"}
$names=if($Local){'OrraViewSea','OrraViewCoast','OrraViewPort'}elseif($Film){0..431 | ForEach-Object {'Orra{0:0000}' -f $_}}else{'PacificMap','PacificDetail','PacificWind','PacificAtlas'}
foreach($name in $names){
    $shot=Get-Item "$PSScriptRoot/Saved/$name.png"
    if($shot.LastWriteTimeUtc -lt $start -or $shot.Length -lt 40000){throw "Invalid capture $name"}
}
if($Film){
    $encoder=python -c "import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())"
    & $encoder -loglevel error -y -framerate 18 -i "$PSScriptRoot/Saved/Orra%04d.png" -frames:v 432 -c:v libx264 -threads 4 -crf 16 -pix_fmt yuv420p -movflags +faststart "$PSScriptRoot/Saved/Trident-Orra.mp4"
    if($LASTEXITCODE){throw 'Encoding failed'}
}
Write-Output $marker
