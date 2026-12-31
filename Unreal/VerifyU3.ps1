# Full Unreal-only regression gate. Scale and footage are deliberately separate options.
param([switch]$Scale,[switch]$Exercise)
$ErrorActionPreference='Stop'
function Test-TridentImages([string]$Name) {
    & python (Join-Path $PSScriptRoot $Name)
    if($LASTEXITCODE){throw "Comparison failed in $Name"}
}
Test-TridentImages 'test_tiles.py'
& "$PSScriptRoot\ColdCheck.ps1"
& "$PSScriptRoot\TripCheck.ps1" -Replay
Test-TridentImages 'test_ocean.py'
& "$PSScriptRoot\WatchCheck.ps1"
& "$PSScriptRoot\TrafficCheck.ps1"
Test-TridentImages 'test_traffic.py'
& "$PSScriptRoot\RegionalCheck.ps1"
Test-TridentImages 'test_regional.py'
& "$PSScriptRoot\WeatherCheck.ps1"
& "$PSScriptRoot\Check.ps1" -Scale:$Scale
if($Exercise){ & "$PSScriptRoot\Capture.ps1" -Exercise }
Write-Output 'Unreal U3 regression gate passed'
