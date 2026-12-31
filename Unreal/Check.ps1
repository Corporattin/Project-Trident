[CmdletBinding()]
param([string]$Engine = "$env:ProgramFiles\Epic Games\UE_5.7\Engine",[switch]$Scale)
$ErrorActionPreference = 'Stop'
if($Scale){ & "$PSScriptRoot\Acceptance.ps1" -Scale }
$editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$log = Join-Path $PSScriptRoot 'Saved\Logs\SurveyCheck.log'
$started = [DateTime]::UtcNow
& $editor "$PSScriptRoot\Trident.uproject" -game -TridentSmoke -unattended -NoSound -NoSplash -NoP4 -NoLiveCoding -RenderOffscreen -windowed -ResX=1280 -ResY=800 -ForceRes -NoScreenMessages "-abslog=$log"
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch 'TRIDENT study passed')) {
    throw "Unreal survey check failed ($LASTEXITCODE), inspect $log"
}
if (Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Fatal error:') { throw "Errors in $log" }
Add-Type -AssemblyName System.Drawing
foreach ($index in 0..2) {
    $shot = Get-Item -LiteralPath "$PSScriptRoot\Saved\Study$index.png"
    if ($shot.LastWriteTimeUtc -lt $started -or $shot.Length -lt 12000) {
        throw "Missing, blank or old capture $index"
    }
    # A loaded mesh can render black. Check the map interior independently of the HUD.
    $image = [Drawing.Bitmap]::new($shot.FullName)
    try {
        $sea = 0
        $land = 0
        $colors = [Collections.Generic.HashSet[int]]::new()
        for ($y = 110; $y -lt $image.Height-95; $y += 8) {
            for ($x = 20; $x -lt $image.Width-20; $x += 8) {
                $pixel = $image.GetPixel($x,$y)
                if ($pixel.B -gt 18 -and $pixel.B -gt $pixel.R+12) { $sea++ }
                if ($pixel.R -gt 40 -and $pixel.R -gt $pixel.B+8) { $land++ }
                [void]$colors.Add($pixel.ToArgb())
            }
        }
        Write-Output "$($shot.Name) ocean=$sea land=$land colors=$($colors.Count)"
        if ($sea -lt 100 -or $land -lt 12 -or $colors.Count -lt 50) {
            throw "Terrain did not render correctly in $($shot.FullName)"
        }
    } finally { $image.Dispose() }
}
Write-Output 'Unreal survey check passed.'
