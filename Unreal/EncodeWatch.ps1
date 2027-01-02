param([Parameter(Mandatory)][string]$Folder,[ValidateSet("Career","Theatre","Creator","Passage")][string[]]$Roles=@("Career","Theatre"))
$ErrorActionPreference='Stop'
$Folder=(Resolve-Path -LiteralPath $Folder).Path
$ffmpeg=python -c 'import imageio_ffmpeg as f;print(f.get_ffmpeg_exe())'
if($LASTEXITCODE){throw 'Cannot locate ffmpeg'}
foreach($role in $Roles){
    $phases=if($role -eq 'Career'){1,2}elseif($role -eq 'Creator'){8}elseif($role -eq 'Passage'){18}else{5}
    $inputOptions=@()
    $count=0
    foreach($phase in $phases){
        if(!(Select-String -SimpleMatch "WATCH journey passed phase $phase" "$Folder/phase$phase.log")){throw 'Incomplete journey'}
        $frames=@(Get-ChildItem "$Folder/Watch$phase-*.png" | Sort-Object Name)
        if($frames.Count -lt 100){throw 'Use WatchJourney.ps1 -Record'}
        foreach($i in 0..($frames.Count-1)){
            if($frames[$i].Name -ne ('Watch{0}-{1:000}.png' -f $phase,$i)){throw 'Dropped frame'}
        }
        $count+=$frames.Count
        $inputOptions+=@('-framerate','12','-i',"$Folder/Watch$phase-%03d.png")
    }
    if($role -eq 'Career'){$inputOptions+=@('-filter_complex','[0:v][1:v]concat=n=2:v=1:a=0')}
    $file="$Folder/$role.mp4"
    & $ffmpeg -v error -n @inputOptions -an -c:v libx264 -preset fast -threads 4 -crf 16 -pix_fmt yuv420p -movflags +faststart $file
    if($LASTEXITCODE){throw "Encoding failed for $role"}
    & $ffmpeg -v error -xerror -i $file -progress "$file.check" -f null -
    if($LASTEXITCODE -or !(Select-String "^frame=$count$" "$file.check")){throw "Decode failed for $role"}
    Write-Output "$file   $count frames   $($count/12) s"
}
