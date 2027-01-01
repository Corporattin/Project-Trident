param([int]$Width=1280,[int]$Height=800)
$ErrorActionPreference='Stop'
$engine="$env:ProgramFiles\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$id=[guid]::NewGuid().ToString("N").ToUpperInvariant()
$folder=Join-Path $PSScriptRoot "Saved/Tests/LongWake/$id"
foreach($i in 1..5){
    if($i -eq 4){
        Set-Content -LiteralPath "$folder/LongWake-Career-0.sav" -Value 'interrupted'
        Set-Content -LiteralPath "$folder/LongWake-Career-0.sav.pending" -Value 'partial'
    }
    $log=Join-Path $PSScriptRoot "Saved/Logs/Ledger$i.log"
    $start=[DateTime]::UtcNow
    $p=Start-Process -FilePath $engine -ArgumentList @("`"$PSScriptRoot\Trident.uproject`"",'-game',"-LedgerPhase=$i","-LedgerRun=$id",'-NoLiveCoding','-NoP4','-unattended','-NoSound','-NoSplash','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoScreenMessages',"-abslog=`"$log`"") -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(180000)){ $p.Kill();throw 'Ledger timed out' }
    if($p.ExitCode -or (Get-Item $log).LastWriteTimeUtc -lt $start -or
       !(Select-String -LiteralPath $log -SimpleMatch "LW recovery passed phase $i") -or
       (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:')){throw "Check $log"}
    $shot=Get-Item "$PSScriptRoot/Saved/Ledger$i.png"
    if($shot.LastWriteTimeUtc -lt $start -or $shot.Length -lt 12000){throw 'Invalid ledger capture'}
    Write-Output "Ledger $i passed"
}
