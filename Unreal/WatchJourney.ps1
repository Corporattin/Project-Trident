[CmdletBinding()]
param([int]$Width=1280,[int]$Height=800,[int]$Seed=17,[int[]]$Scenario=@(1,2,3,5,6,7),
      [string]$ReportDirectory="$PSScriptRoot/Saved/Tests/Watch",[string]$Package,[string]$LegacyFixtures,[switch]$Record,[switch]$Measure,[switch]$DrawBehind,[string]$ImportFile)
$ErrorActionPreference='Stop'
$run=[guid]::NewGuid().ToString('N').ToUpperInvariant()
$out=Join-Path $ReportDirectory $run
New-Item -ItemType Directory -Path $out | Out-Null
Write-Output $out
$editor="$env:ProgramFiles/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$base=@("`"$PSScriptRoot/Trident.uproject`"",'-game')
if($Package){
    $editor=(Resolve-Path -LiteralPath $Package).Path
    $base=@("-UserDir=`"$out/Profile`"")
}
if($LegacyFixtures){
    $saved=if($Package){"$out/Profile/Saved"}else{"$PSScriptRoot/Saved"}
    $archive=New-Item -ItemType Directory -Force "$saved/Tests/Watch/$run/Archive"
    foreach($role in 'Theatre','Career'){
        foreach($slot in 0,1){
            Copy-Item -LiteralPath "$LegacyFixtures/LongWake-$role-$slot.sav" -Destination $archive
        }
    }
    $Scenario+=4
}
if($ImportFile){
    $workspace=if($Package){"$out/Profile/Saved/Tests/Watch/$run/Workshop"}else{"$PSScriptRoot/Saved/Tests/Watch/$run/Workshop"}
    New-Item -ItemType Directory -Force $workspace | Out-Null
    Copy-Item -LiteralPath $ImportFile -Destination "$workspace/Import.trident"
}
if($DrawBehind){$base+='-WatchDrawBehind'}
if($Measure){
    if($Record){throw 'Use separate timing and film runs'}
    $base+=@('-WatchMeasure','-NoVSync','-NoAnalytics','-trace=cpu,frame,gpu,bookmark,file,loadtime')
}
if($Record){$base+='-WatchRecord'}
foreach($phase in $Scenario){
    $log=Join-Path $out "phase$phase.log"
    $options=$base+@("-LivePhase=$phase","-WatchRun=$run","-WatchSeed=$Seed",'-NoLiveCoding','-NoP4','-unattended','-NoSound','-NoSplash','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoScreenMessages',"-abslog=`"$log`"")
    if($Measure){$options+="-tracefile=`"$out/phase$phase.utrace`""}
    $options -join ' ' | Set-Content "$out/phase$phase.txt"
    $p=Start-Process -FilePath $editor -ArgumentList $options -WindowStyle Hidden -PassThru
    if(!$p.WaitForExit($(if($Record -or $Measure){900000}else{180000}))){$p.Kill();throw "Watch phase $phase timed out"}
    if($Package -and $editor -match 'Shipping'){
        $marker="$out/Profile/Saved/Tests/Watch/$run/Phase$phase.ok"
        if($p.ExitCode -or !(Test-Path $marker) -or (Get-Content $marker -Raw) -ne "WATCH journey passed phase $phase"){throw "Missing Shipping success $marker"}
        Write-Output "Passed Shipping phase $phase"
        continue
    }
    if($p.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch "WATCH journey passed phase $phase") -or
       (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:|Ensure condition failed|LogSpawn: Warning: SpawnActor failed|LogStreaming: Warning: (Failed to read file(?!.*Engine/Platforms/VisionOS/)|LoadPackage: SkipPackage)')){throw "Check $log"}
    Write-Output "Passed phase $phase"
}
