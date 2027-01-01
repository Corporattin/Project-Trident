param([Parameter(Mandatory)][string]$Baseline,[int]$Pairs=3)
$ErrorActionPreference='Stop'
$folder=(New-Item -ItemType Directory -Path "$PSScriptRoot/Saved/Pairs-$(New-Guid)").FullName
Write-Output $folder
$editor="$env:ProgramFiles/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$rows=foreach($i in 1..$Pairs){
    $order=if($i%2){'Before','After'}else{'After','Before'}
    foreach($run in $order){
        $root=if($run -eq 'Before'){(Resolve-Path -LiteralPath $Baseline).Path}else{$PSScriptRoot}
        $log="$folder/$run$i.log"
        $start=[DateTime]::UtcNow
        $argsList=@("`"$root/Trident.uproject`"",'-game','-Crowd','-U36Scale','-unattended','-NoSound','-NoSplash','-NoP4','-NoLiveCoding','-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-NoScreenMessages','-NoVSync','-NoAnalytics',"-abslog=`"$log`"")
        $argsList -join ' ' | Set-Content "$folder/$run$i.txt"
        $p=Start-Process -FilePath $editor -ArgumentList $argsList -WindowStyle Hidden -PassThru
        if(!$p.WaitForExit(180000)){$p.Kill();throw 'Crowd run timed out'}
        $shot=Get-Item "$root/Saved/ScaleCrowd.png"
        $body=Get-Content $log -Raw
        if($p.ExitCode -or $shot.LastWriteTimeUtc -lt $start -or $body -match 'Log\w+: Error:|Fatal error:|Ensure condition failed' -or
           $body -notmatch 'U36 passed scale' -or $body -notmatch 'instances=100 batches=[12]'){throw "Check $log"}
        if($body -notmatch 'extras=100 trips=0 p95/p99 Game ([\d.]+) ([\d.]+) Render ([\d.]+) ([\d.]+) ms RSS ([\d.]+) MiB sim [\d.]+ ticks/s wall ([\d.]+)'){throw "Missing counters in $log"}
        Copy-Item $shot.FullName "$folder/$run$i.png"
        [pscustomobject]@{Pair=$i;Run=$run;Game95=$Matches[1];Game99=$Matches[2];Render95=$Matches[3];Render99=$Matches[4];MiB=$Matches[5];Wall=$Matches[6];ProcessSeconds=([DateTime]::UtcNow-$start).TotalSeconds}
    }
}
$rows | Export-Csv -NoTypeInformation "$folder/paired.csv"
$rows | Format-Table
