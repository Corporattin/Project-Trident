param([switch]$Clip)
$ErrorActionPreference='Stop'
$cases=if($Clip){'FieldClip'}else{'FieldTest','FieldResume'}
foreach($case in $cases){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    $start=[DateTime]::UtcNow
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
    if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'Regional (test|recording) passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
    (Select-String -LiteralPath $log -Pattern 'Regional .*passed|Field peak').Line
    if($Clip){
        foreach($n in 1..720){
            if((Get-Item ("$PSScriptRoot\Saved\Regional{0:000}.png" -f $n)).LastWriteTimeUtc -lt $start){throw "Stale frame $n"}
        }
    }
}
