param([Parameter(Mandatory)][string]$Install)
$ErrorActionPreference='Stop'
$pak=Get-Item "$Install/Trident/Content/Paks/Trident-Windows.pak"
$tool="$env:ProgramFiles/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealPak.exe"
$out=(New-Item -ItemType Directory "$PSScriptRoot/Saved/Pak-$(New-Guid)").FullName
foreach($filter in '*.ini','*/Content/Campaigns/*'){
    & $tool $pak.FullName -Extract $out "-Filter=$filter" *>> "$out/inspect.log"
    if($LASTEXITCODE){throw "Cannot inspect $filter"}
}
$cfg="$out/Trident/Config/DefaultEngine.ini"
if(!(Test-Path $cfg)){throw 'No packed engine config'}
$issues=Get-ChildItem "$out/Trident/Config" -Recurse -File | Select-String -Pattern 'SecurityToken=.+|[A-Za-z]:[\\/]Users[\\/]|^\s*(AccessToken|Password|PrivateKey|ApiKey)=.+'
if($issues){throw "Inspect packed settings at $out before using this installation"}
$assets=Get-ChildItem "$PSScriptRoot/Content/Campaigns" -File
foreach($asset in $assets){
    $packed=Get-FileHash "$out/Trident/Content/Campaigns/$($asset.Name)"
    if($packed.Hash -ne (Get-FileHash $asset.FullName).Hash){throw "Packed data differs for $($asset.Name)"}
}
Write-Output "$out verified $($assets.Count) campaign files and checked project configuration"
