[CmdletBinding()]
param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.7\Engine",
      [string]$Zip = "$env:TEMP\CesiumForUnreal-57-v2.33.0.zip")
$ErrorActionPreference = "Stop"
$Build = Join-Path $Engine 'Build\BatchFiles\Build.bat'
if (!(Test-Path -LiteralPath $Build)) { throw 'Specify the UE 5.7 Engine directory with -Engine.' }
$Plugin = Join-Path $PSScriptRoot 'Plugins\CesiumForUnreal'
if (!(Test-Path -LiteralPath $Plugin)) {
    if (!(Test-Path -LiteralPath $Zip)) {
        $url = 'https://github.com/CesiumGS/cesium-unreal/releases/download/v2.33.0/CesiumForUnreal-57-v2.33.0.zip'
        curl.exe --fail --location --retry 2 --output $Zip $url
        if ($LASTEXITCODE) { throw 'Cesium download failed' }
    }
    $digest = 'ce7a16aeb2e0f6c3614933ce0e071a310fed8f725842536e47b1eff5c37dac65'
    if ((Get-FileHash -LiteralPath $Zip).Hash -ne $digest) { throw 'Unexpected Cesium package digest' }
    $plugins = Join-Path $PSScriptRoot 'Plugins'
    New-Item -ItemType Directory -Force $plugins | Out-Null
    tar.exe -xf $Zip -C $plugins
    if ($LASTEXITCODE) { throw 'Plugin extraction failed' }
}
$Version = (Get-Content "$Plugin\CesiumForUnreal.uplugin" -Raw | ConvertFrom-Json).VersionName
if ($Version -ne '2.33.0') { throw "Existing plugin version $Version differs from 2.33.0. Preserving it." }
# Project-local fix for UE's uninitialized-property error in the pinned 2.33.0 source.
# Touch only the exact original file shipped in the verified archive.
$header = Join-Path $Plugin 'Source\CesiumRuntime\Public\CesiumFeaturesMetadataDescription.h'
if ((Get-FileHash $header).Hash -eq 'D8AC981D3AFD43F977F1AD10604FCD4953F04251751DF7CB2F3EFB99F9D282A3') {
    $source = [IO.File]::ReadAllText($header)
    [IO.File]::WriteAllText($header, $source.Replace('ECesiumMetadataStatisticSemantic Semantic;',
        'ECesiumMetadataStatisticSemantic Semantic = ECesiumMetadataStatisticSemantic::None; // Trident: initialize for UE 5.7'))
}
& $Build TridentEditor Win64 Development "-Project=$PSScriptRoot\Trident.uproject" -WaitMutex -MaxParallelActions=4
if ($LASTEXITCODE) { throw 'TridentEditor build failed' }
