param([switch]$Film)
$ErrorActionPreference='Stop'
$cases=@("WatchTest","WatchResume")
if($Film){$cases=@("WatchFilm")}
foreach($case in $cases){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    $start=[DateTime]::UtcNow
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
    if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'Watch passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
    (Select-String -LiteralPath $log -Pattern 'Watch ').Line
    if($Film){
        foreach($n in 0..599){
            if((Get-Item ("$PSScriptRoot\Saved\Bridge{0:0000}.png" -f $n)).LastWriteTimeUtc -lt $start){throw "Stale frame $n"}
        }
        $encoder=python -c "import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())"
        & $encoder -loglevel error -y -framerate 15 -i "$PSScriptRoot\Saved\Bridge%04d.png" -frames:v 600 -c:v libx264 -pix_fmt yuv420p -crf 16 -movflags +faststart "$PSScriptRoot\Saved\Trident-U35b.mp4"
        if($LASTEXITCODE){throw "Encoding failed"}
    }
}
