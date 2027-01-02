[CmdletBinding()]
param([Parameter(Mandatory)][string]$Install,[Parameter(Mandatory)][string]$ImportFile,
      [Parameter(Mandatory)][string]$LegacyFixtures,[int]$Width=1280,[int]$Height=800,
      [switch]$Short)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Install).Path
$bins=@(Get-ChildItem "$root/Trident/Binaries/Win64/Trident*.exe")
if($bins.Count -ne 1){throw 'Choose one configuration per installation'}
$out=New-Item -ItemType Directory -Path "$PSScriptRoot/Saved/Release-$(New-Guid)"
$inventory="$out/Inventory.csv"
Write-Output $out.FullName
& "$PSScriptRoot/AuditInstall.ps1" -Install $root -Inventory $inventory
$run=@{Package=$bins[0].FullName;ReportDirectory=$out.FullName;Width=$Width;Height=$Height}
$phases=if($Short){1,2,5,7,9,11,18}else{1,2,3,5,6,7,8,9,11,12,13,14,15,16,17,19,20,22}
& "$PSScriptRoot/WatchJourney.ps1" @run -LegacyFixtures $LegacyFixtures -Scenario $phases
& "$PSScriptRoot/WatchJourney.ps1" @run -ImportFile $ImportFile -Scenario 10,21
& "$PSScriptRoot/AuditInstall.ps1" -Install $root -Inventory $inventory -Verify
Write-Output 'Package checks passed'
