param([switch]$Replay)
$ErrorActionPreference='Stop'
if($Replay){ & "$PSScriptRoot\Acceptance.ps1" }
foreach($case in 'TripTest','TripResume'){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
    if($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'TRIDENT voyage passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:')){throw "Failure in $log"}
    if (!(Select-String -LiteralPath $log -SimpleMatch 'Spectral FFT direct sum, variance and wrap passed')) {
        throw "Spectral reference check missing in $log"
    }
    (Select-String -LiteralPath $log -SimpleMatch 'TRIDENT voyage passed').Line
}
