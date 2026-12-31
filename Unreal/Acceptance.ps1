param([switch]$Scale,[switch]$Exercise)
$ErrorActionPreference='Stop'
$cases=@('U36Audit','U36Restart')
if($Scale){$cases=@('Solo','Crowd','Schedule')}
if($Exercise){$cases=@('U36Exercise')}
foreach($case in $cases){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    $start=[DateTime]::UtcNow
    $flags=@("-$case")
    if($Scale){$flags+='-U36Scale'}
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game @flags -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ForceRes -NoScreenMessages -NoVSync -NoAnalytics "-abslog=$log"
    (Select-String -LiteralPath $log -Pattern 'U36 |TRIDENT:').Line
    if($LASTEXITCODE -or (Get-Item $log).LastWriteTimeUtc -lt $start -or !(Select-String -LiteralPath $log -Pattern 'U36 passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
}
