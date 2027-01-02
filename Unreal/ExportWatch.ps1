param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference='Stop'
$insights="$env:ProgramFiles/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealInsights.exe"
$root=(Resolve-Path -LiteralPath $Folder).Path
$traces=@(Get-ChildItem -LiteralPath $root -Filter '*.utrace')
if(!$traces.Count){throw 'No Unreal Insights captures'}
foreach($trace in $traces){
    $stem=$trace.BaseName
    $cmd="TimingInsights.ExportTimingEvents $root/$stem-events.csv -columns=ThreadName,TimerName,StartTime,Duration,Depth"
    $options=@("-OpenTraceFile=`"$($trace.FullName)`"","-ABSLOG=`"$root/$stem-export.log`"",'-AutoQuit','-NoUI',"-ExecOnAnalysisCompleteCmd=`"$cmd`"")
    $proc=Start-Process $insights -ArgumentList $options -WorkingDirectory $root -WindowStyle Hidden -PassThru
    if(!$proc.WaitForExit(120000)){$proc.Kill();throw 'Insights timeout'}
    if($proc.ExitCode -or !(Test-Path "$root/$stem-events.csv")){throw "Review $stem-export.log"}
    Write-Output "$stem exported"
}
