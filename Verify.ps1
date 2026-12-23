$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$engine = "$HOME\Desktop\Godot_v4.8-stable_win64.exe"
foreach ($case in @("test","nav_test","patrol_test","ui_test","play_test")) {
    $frames = if ($case -eq "play_test") {550} else {50}
    $out = & $engine --fixed-fps 30 --log-file "$env:TEMP\Trident-$case.log" --script "$case.gd" --quit-after $frames 2>&1 | Out-String
    Write-Output $out
    $marker = if ($case -eq "test") {"Watch complete"} else {"passed"}
    if ($LASTEXITCODE -ne 0 -or $out -match "SCRIPT ERROR|Assertion failed|Parse Error" -or $out -notmatch $marker) { throw "$case failed or timed out" }
}
