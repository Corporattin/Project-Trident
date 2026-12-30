$ErrorActionPreference='Stop'
$started=[DateTime]::UtcNow
foreach($case in 'WeatherTest','WeatherResume'){
    $log="$PSScriptRoot\Saved\Logs\$case.log"
    & "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PSScriptRoot\Trident.uproject" -game "-$case" -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
    if($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'U3 weather passed') -or (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Failed to compile Material')){throw "Failure in $log"}
    (Select-String -LiteralPath $log -Pattern 'U3 weather passed|U3 atlas').Line
}
foreach($shot in 'Buoy','Ship','Peak','Save','Resume','Lag'){
    $file=Get-Item "$PSScriptRoot\Saved\Weather$shot.png"
    if($file.LastWriteTimeUtc -lt $started -or $file.Length -lt 12000){throw "Invalid $shot capture"}
}
& python "$PSScriptRoot\test_weather.py"
if($LASTEXITCODE){throw 'Weather replay render mismatch'}
