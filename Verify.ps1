$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
$engine = "$HOME\Desktop\Godot_v4.8-stable_win64.exe"
if ($env:TRIDENT_GODOT) { $engine = $env:TRIDENT_GODOT }
function Invoke-TridentCheck {
    param([string]$Case,[string]$Expected,[int]$Frames=50,[int]$Fps=30,[switch]$Headless)
    $flags = @("--fixed-fps",$Fps,"--log-file","$env:TEMP\Trident-$([IO.Path]::GetFileName($Case)).log","--script","$Case.gd","--quit-after",$Frames)
    if ($Headless) { $flags += "--headless" }
    $outputText = & $engine @flags 2>&1 | Out-String
    $code = $LASTEXITCODE
    $clean = $outputText -replace "(?m)^ERROR: Can't create shader cache folder,.*$",""
    if ($code -ne 0 -or $clean -match "ERROR:|Assertion failed|Parse Error" -or $clean -notmatch $Expected) {
        Write-Output $outputText
        throw "$Case failed or timed out"
    }
    Write-Output "PASS    $Case"
}
Invoke-TridentCheck test '3 Watch complete' -Headless
Invoke-TridentCheck nav_test 'Navigation and camera passed'
Invoke-TridentCheck patrol_test 'Patrol passed' -Headless
Invoke-TridentCheck ui_test 'Menu and pause passed'
Invoke-TridentCheck play_test 'Ship only patrol passed' 550
Invoke-TridentCheck living/sim_test 'Simulation passed' -Headless
Invoke-TridentCheck living/watch_test 'Seed sweep passed' -Headless
Invoke-TridentCheck living/playthrough 'Living patrol passed' 1850 4
Invoke-TridentCheck living/failure_test 'Failure and scenario transitions passed' 690 4
Invoke-TridentCheck living/coast_test 'Coast checks passed' -Headless
Invoke-TridentCheck living/region_test 'Geographic sweep passed' -Headless
Invoke-TridentCheck living/chart_test 'Coastal input passed' 850 4
Invoke-TridentCheck living/weather_test 'Weather input passed' 760 4
Invoke-TridentCheck loadout_test 'Loadout matrix passed' -Headless
Invoke-TridentCheck fleet_play 'Equipment and replay passed' 640 6
Invoke-TridentCheck harbor_test 'Harbor sweep passed' -Headless
Invoke-TridentCheck harbor_play 'Harbor play passed' 780 6
Invoke-TridentCheck living/kite_test 'Kite patrol passed' 1250 4
Invoke-TridentCheck living/patrol_pair 'Pair patrol passed' 900 4
Invoke-TridentCheck living/lighting_test 'Lighting views passed' 150 6
Invoke-TridentCheck living/split_test 'Split map passed' 150 6
Invoke-TridentCheck living/wake_test 'Wake replay passed' 160 6
Invoke-TridentCheck living/depart_test 'Departure replay passed' 800 4
Invoke-TridentCheck living/motion_test 'Relative motion passed' 160 6
Invoke-TridentCheck living/spectrum_test 'Sea passage passed' 230 6
Invoke-TridentCheck living/sea_state_test 'Sea state profiles passed' 180 6
Invoke-TridentCheck living/wave_parity 'Wave parity passed' 230 6
Invoke-TridentCheck living/approach_test 'Approach passed' 380 12
Invoke-TridentCheck living/aviation_test 'Flight and audio passed' 480 30
Invoke-TridentCheck living/kite_camera_test 'Kite camera passed' 1150 30
Write-Output "All Trident checks passed."
