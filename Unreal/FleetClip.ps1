$ErrorActionPreference='Stop'
$case='FleetClip'
$log="$PSScriptRoot\Saved\Logs\$case.log"
$start=[DateTime]::UtcNow
& "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'Fleet showcase passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
(Select-String -LiteralPath $log -Pattern 'Traffic schedule|Fleet showcase').Line
foreach($n in 1..960){
    if((Get-Item ("$PSScriptRoot\Saved\Fleet{0:0000}.png" -f $n)).LastWriteTimeUtc -lt $start){throw "Stale frame $n"}
}
