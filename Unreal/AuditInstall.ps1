[CmdletBinding()]
param([Parameter(Mandatory)][string]$Install,[Parameter(Mandatory)][string]$Inventory,[switch]$Verify)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Install).Path
$files=@(Get-ChildItem -LiteralPath $root -Recurse -File | Sort-Object FullName)
if(!$files.Count -or !(Test-Path "$root/Trident.exe")){throw 'Expected Windows installation root'}
$items=foreach($f in $files){
    $relative=[IO.Path]::GetRelativePath($root,$f.FullName).Replace('\','/')
    if($relative -match '(^|/)(Saved|SaveGames|LiveWatches|Workshop|Intermediate|\.git)/|\.(sav|lw2|ps1save|key|pem|pfx|env|pdb)$'){throw "Unexpected private file $relative"}
    [pscustomobject]@{Path=$relative;Bytes=$f.Length;SHA256=(Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash}
}
foreach($expected in 'Trident/Content/Corridor/tileset.json','Trident/Content/Paks/*.pak','Trident/Binaries/Win64/*.exe'){
    if(!($items.Path -like $expected)){throw "Missing $expected"}
}
if(@($items.Path -like 'Trident/Content/Corridor/*.glb').Count -ne 15){throw 'Incomplete corridor'}
$manifest=Get-Content -LiteralPath "$root/Manifest_UFSFiles_Win64.txt" | ForEach-Object {($_ -split "\s+")[0]}
foreach($required in 'Engine/Content/Maps/Entry.umap','Engine/Content/Localization/Engine/en/Engine.locres',
    'Trident/Plugins/CesiumForUnreal/CesiumForUnreal.uplugin','Trident/Plugins/CesiumForUnreal/Content/CesiumCreditSystemBP.uasset',
    'Engine/Plugins/Runtime/SunPosition/Resources/SunPosition.png','Trident/Content/ShaderArchive-Global-*.ushaderbytecode',
    'Trident/Content/M_TridentFleet.uasset','Trident/Content/M_TridentHull.uasset','Trident/Content/M_TridentSea.uasset',
    'Trident/Content/Campaigns/Seam.csv','Trident/Content/Campaigns/Watch.json','Trident/Content/Campaigns/LongWake.json',
    'Trident/Content/Campaigns/Orra.pack','Trident/Content/Campaigns/Orra.csv','Trident/Content/Campaigns/Orra.z',
    'Trident/Content/Campaigns/Pacific.f32','Trident/Content/Buoy42058.csv','Trident/Content/WeatherReference.csv',
    'Trident/Content/Caribbean.mask','Trident/Content/Coasts.dat','Trident/Content/Traffic34.csv'){
    if(!($manifest -like $required)){throw "Missing UFS manifest entry $required"}
}
if($manifest -match '(^|/)(Saved|SaveGames|LiveWatches|Workshop|Developers)/|\.(sav|lw2|ps1save|key|pem|pfx|env)$'){throw 'Unexpected private UFS entry'}
if($Verify){
    $changes=Compare-Object (Import-Csv -LiteralPath $Inventory) $items -Property Path,Bytes,SHA256
    if($changes){$changes | Format-Table;throw 'Installation differs from reference'}
}else{
    $items | Export-Csv -LiteralPath $Inventory -NoClobber
}
Write-Output "$($items.Count) files, $(($items | Measure-Object Bytes -Sum).Sum) bytes. File integrity only. Inspect packed data and runtime separately."
