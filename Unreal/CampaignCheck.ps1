[CmdletBinding()]
param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.7\Engine",[int]$Width=1280,[int]$Height=800)
$ErrorActionPreference='Stop'
$log=Join-Path $PSScriptRoot 'Saved\Logs\CampaignCheck.log'
$save=Join-Path $PSScriptRoot 'Saved\Passage.u1'
function Get-PassageFingerprint {
    if(Test-Path -LiteralPath $save){ (Get-FileHash -LiteralPath $save).Hash }
}
$before=Get-PassageFingerprint
$fixture=Join-Path $PSScriptRoot 'Saved/CampaignTest'
New-Item -ItemType Directory -Force -Path $fixture | Out-Null
Copy-Item -LiteralPath "$PSScriptRoot/Content/Campaigns/Kingston.json" -Destination "$fixture/Trident-area.json"
$started=[DateTime]::UtcNow
$editor=Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$process=Start-Process -FilePath $editor -ArgumentList @("`"$PSScriptRoot\Trident.uproject`"",'-game','-CampaignTrial','-NoLiveCoding','-NoP4','-unattended','-NoSound','-NoSplash','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoScreenMessages',"-abslog=`"$log`"") -PassThru -WindowStyle Hidden
if(!$process.WaitForExit(180000)){ $process.Kill(); throw 'Campaign check timed out' }
if($before -ne (Get-PassageFingerprint)){throw 'Live voyage save changed'}
if($process.ExitCode -ne 0 -or (Get-Item $log).LastWriteTimeUtc -lt $started -or
    !(Select-String -LiteralPath $log -SimpleMatch 'TRIDENT campaign checks passed') -or
    (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:')){throw "Campaign check failed. Inspect $log"}
foreach($name in 'Opening','Second','Theatre','Loss','Atlas','Bridge'){
    $shot=Get-Item "$PSScriptRoot\Saved\Campaign$name.png"
    if($shot.LastWriteTimeUtc -lt $started -or $shot.Length -lt 12000){throw "Invalid capture $name"}
}
Write-Output 'Unreal campaign checks passed'
