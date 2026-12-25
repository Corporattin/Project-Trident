$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
$engine = "$HOME\Desktop\Godot_v4.8-stable_win64.exe"
if ($env:TRIDENT_GODOT) { $engine = $env:TRIDENT_GODOT }
# Discover Godot test entry points before starting the long graphics replays.
$registered = @(Select-String -LiteralPath $PSCommandPath -Pattern '^Invoke-TridentCheck (\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
$entries = Get-ChildItem -Path .,"./living" -Filter "*.gd" -File | Where-Object {
    (Get-Content $_.FullName -TotalCount 1) -match '^extends (SceneTree|".*(test|playthrough)\.gd")'
}
foreach ($entry in $entries) {
    $caseName = $entry.BaseName
    if ($entry.Directory.Name -eq 'living') { $caseName = "living/$caseName" }
    if ($caseName -ne "living/sea_bench" -and $caseName -notin $registered) { throw "Unregistered test $caseName" }
}
foreach ($caseName in $registered) {
    if (-not (Test-Path -LiteralPath "$caseName.gd")) { throw "Missing test $caseName" }
}
$previousData = $env:APPDATA
$runDir = Join-Path $env:TEMP ("TridentQA-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $runDir | Out-Null
Write-Output "Running $($registered.Count) checks. Logs in $runDir"
function Invoke-TridentCheck {
    param([string]$Case,[string]$Expected,[int]$Frames=50,[int]$Fps=30,[switch]$Headless,[switch]$ResumeCareer,[switch]$Refit)
    $flags = @("--disable-vsync","--fixed-fps",$Fps,"--log-file","$runDir\Trident-$([IO.Path]::GetFileName($Case))-$Fps.log","--script","$Case.gd","--quit-after",$Frames)
    if ($Refit) { $flags += @("--","--refit-test") }
    if ($ResumeCareer) { $flags += @("--","--resume-career-test") }
    if ($Headless) { $flags += "--headless" }
    try {
        $env:APPDATA = $runDir
        $outputText = & $engine @flags 2>&1 | Out-String
        $code = $LASTEXITCODE
    } finally { $env:APPDATA = $previousData }
    $clean = $outputText -replace "(?m)^ERROR: Can't create shader cache folder,.*$",""
    if ($code -ne 0 -or $clean -match "ERROR:|Assertion failed|Parse Error" -or -not $clean.Contains($Expected)) {
        Write-Output $outputText
        throw "$Case failed or timed out"
    }
    Write-Output "PASS    $Case ($Fps fps)"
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
Invoke-TridentCheck living/career_test 'Career round trip passed' 1500 4
Invoke-TridentCheck living/career_test 'Career relaunch passed' 90 6 -ResumeCareer
Invoke-TridentCheck living/career_test 'Refit voyage passed' 520 4 -Refit
Invoke-TridentCheck living/depart_test 'Departure replay passed' 800 4
Invoke-TridentCheck living/motion_test 'Relative motion passed' 160 6
Invoke-TridentCheck living/spectrum_test 'Sea passage passed' 230 6
Invoke-TridentCheck living/sea_state_test 'Sea state profiles passed' 180 6
Invoke-TridentCheck living/wave_parity 'Wave parity passed' 230 6
Invoke-TridentCheck living/approach_test 'Approach passed' 380 12
Invoke-TridentCheck living/aviation_test 'Flight and audio passed' 480 30
Invoke-TridentCheck living/kite_camera_test 'Kite camera passed' 1150 30
Invoke-TridentCheck living/kite_camera_test 'Kite camera passed' 2300 60
Write-Output "All Trident checks passed."
