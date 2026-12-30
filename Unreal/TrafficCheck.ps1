param([switch]$Clip)
$ErrorActionPreference='Stop'
$cases=if($Clip){'TrafficClip'}else{'TrafficTest','TrafficResume','TrafficCold'}
foreach($case in $cases){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    $start=[DateTime]::UtcNow
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
    if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'Civil (test|recording) passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
    (Select-String -LiteralPath $log -Pattern 'Traffic schedule|Civil |Dwell ').Line
    if($Clip){
        foreach($n in 1..720){
            if((Get-Item ("$PSScriptRoot\Saved\Civil{0:000}.png" -f $n)).LastWriteTimeUtc -lt $start){throw "Stale frame $n"}
        }
    }
}
