# Compare the same 100-actor shot. Reverse ordering between pairs to limit warmup bias.
param([ValidateRange(1,10)][int]$Pairs=3)
$ErrorActionPreference='Stop'
$editor="$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$rows=foreach($i in 1..$Pairs){
    $modes=if($i%2){'Raw','Grouped'}else{'Grouped','Raw'}
    foreach($mode in $modes){
        $flags=@('-Crowd','-U36Scale')
        if($mode -eq 'Raw'){$flags+='-RawCrowd'}
        $log="$PSScriptRoot\Saved\Logs\Fleet$mode$i.log"
        $start=[DateTime]::UtcNow
        & $editor "$PSScriptRoot\Trident.uproject" -game @flags -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ForceRes -NoScreenMessages -NoVSync -NoAnalytics "-abslog=$log" | Out-Host
        $shot=Get-Item "$PSScriptRoot\Saved\ScaleCrowd.png"
        $text=Get-Content $log -Raw
        if($LASTEXITCODE -or $shot.LastWriteTimeUtc -lt $start -or $text -match 'Log\w+: Error:|Fatal error:|Failed to compile Material' -or $text -notmatch 'U36 passed scale'){throw "Check $log"}
        if($mode -eq 'Grouped' -and $text -notmatch 'instances=100 batches=[12]'){throw 'Actor count changed'}
        if($text -notmatch 'extras=100 trips=0 p95/p99 Game ([\d.]+) ([\d.]+) Render ([\d.]+) ([\d.]+) ms RSS ([\d.]+) MiB sim [\d.]+ ticks/s wall ([\d.]+)'){throw 'Missing counters'}
        Copy-Item $shot.FullName "$PSScriptRoot\Saved\Fleet$mode$i.png" -Force
        [pscustomobject]@{Pair=$i;Mode=$mode;Game95=$Matches[1];Game99=$Matches[2];Render95=$Matches[3];Render99=$Matches[4];MiB=$Matches[5];Wall=$Matches[6]}
    }
}
$rows | Export-Csv -NoTypeInformation "$PSScriptRoot\Saved\FleetTimes.csv"
$rows | Format-Table
& python "$PSScriptRoot/test_fleet_render.py"
if($LASTEXITCODE){throw 'Fleet image comparison failed'}
