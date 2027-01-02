[CmdletBinding()]
param([Parameter(Mandatory)][string]$Workspace,[ValidateSet("Development","Shipping")][string[]]$Configurations=@("Development","Shipping"))
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($Workspace)
if(Test-Path -LiteralPath $root){throw 'Choose a new isolated build folder'}
Push-Location $PSScriptRoot
try{
    $rev=git rev-parse --short HEAD
    if($LASTEXITCODE){throw 'Cannot identify project revision'}
    $pending=git status --porcelain -- Source Config Content Trident.uproject
    if($LASTEXITCODE -or $pending){throw 'Build from a verified source and content revision'}
    New-Item -ItemType Directory $root | Out-Null
    git archive --format=zip --output="$root/source.zip" HEAD Source Config Trident.uproject
    if($LASTEXITCODE){throw 'Cannot archive project'}
    Expand-Archive "$root/source.zip" $root
    Copy-Item Plugins "$root/Plugins" -Recurse
    New-Item -ItemType Directory "$root/Content" | Out-Null
    Copy-Item Content/* -Exclude Developers,Collections,CesiumSettings -Destination "$root/Content" -Recurse
    $uat="$env:ProgramFiles/Epic Games/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat"
    Set-Location $root
    foreach($config in $Configurations){
        $dir="$root/Build $config"
        & $uat BuildCookRun "-project=$root/Trident.uproject" -noP4 -platform=Win64 "-clientconfig=$config" -build -cook -stage -pak -archive "-archivedirectory=$dir" -unattended -utf8output -nodebuginfo *> "$config.log"
        if($LASTEXITCODE -or !(Select-String -Path "$config.log" -SimpleMatch 'BUILD SUCCESSFUL')){throw "Review $config.log"}
        & "$PSScriptRoot/AuditPack.ps1" -Install "$dir/Windows"
        & "$PSScriptRoot/AuditInstall.ps1" -Install "$dir/Windows" -Inventory "$dir/$rev-$config.csv"
    }
}finally{Pop-Location}
