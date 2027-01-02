[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package)
$ErrorActionPreference='Stop'
$out=(New-Item -ItemType Directory "$PSScriptRoot/Saved/Desk-$(New-Guid)").FullName
Write-Output $out
$summary=foreach($pair in 1..3){
    $order=if($pair%2){'Behind','Desk'}else{'Desk','Behind'}
    foreach($mode in $order){
        $behind=$mode -eq 'Behind'
        $dest="$out/$pair-$mode"
        $result=& "$PSScriptRoot/WatchJourney.ps1" -Measure -DrawBehind:$behind -Scenario 1 -Package $Package -ReportDirectory $dest -Width 1280 -Height 800
        if($result[-1] -ne 'Passed phase 1'){throw "No marker $dest"}
        $file=Get-ChildItem $dest -Filter Timing1.csv -Recurse
        $ms=@(Import-Csv $file.FullName | Where-Object {[int]$_.step -gt 0} | ForEach-Object {[double]$_.ms} | Sort-Object)
        if($ms.Count -ne 155){throw "Unexpected frame count $dest"}
        [pscustomobject]@{Pair=$pair;Mode=$mode;P50=$ms[77];P95=$ms[147];P99=$ms[153];Worst=$ms[-1];Over100=@($ms | Where-Object {$_ -gt 100}).Count}
    }
}
$summary | Export-Csv "$out/summary.csv"
$summary | Format-Table
