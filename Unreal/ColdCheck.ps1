# Build an isolated launch fixture. The player's Content and Saved directories stay untouched.
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot 'Saved\ColdFixture'
$game=Join-Path $root 'Trident.uproject'
$bin=Join-Path $root 'Binaries\Win64'
$content=Join-Path $root 'Content'
$null=New-Item -ItemType Directory -Force -Path $bin,$content,"$root\Config","$root\Saved\Logs"
$desc=Get-Content "$PSScriptRoot\Trident.uproject" -Raw | ConvertFrom-Json
$desc | Add-Member -NotePropertyName AdditionalPluginDirectories -NotePropertyValue @("$PSScriptRoot\Plugins")
$desc | ConvertTo-Json -Depth 10 | Set-Content $game -Encoding ascii
Copy-Item "$PSScriptRoot\Binaries\Win64\UnrealEditor-Trident.dll","$PSScriptRoot\Binaries\Win64\UnrealEditor.modules" $bin
Copy-Item "$PSScriptRoot\Config\*.ini" "$root\Config"
Copy-Item "$PSScriptRoot\Content\Corridor" $content -Recurse -Force
Get-ChildItem "$PSScriptRoot\Content" -File | Where-Object Name -ne 'Traffic34.csv' | Copy-Item -Destination $content -Force
$csv=Join-Path $content 'Traffic34.csv'
if(Test-Path -LiteralPath $csv){throw 'Use a fresh fixture directory for missing-file test'}
$log="$root\Saved\Logs\Missing.log"
& "$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $game -game -U36Audit -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -NoAnalytics "-abslog=$log"
if(!(Select-String -LiteralPath $log -SimpleMatch 'TRIDENT: Missing regional pack asset') -or (Select-String -LiteralPath $log -Pattern 'Fatal error:|U36 passed')){throw 'Missing traffic fixture not rejected as expected'}
Write-Output 'Missing traffic rejected at cold launch'
