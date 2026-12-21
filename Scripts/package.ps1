# Windows PowerShell 7, UE 5.9. Run from anywhere. Do not keep the editor or game open during a rebuild.
param(
    [string] $Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [switch] $Verify,
    [switch] $ReuseCook,
    [string] $OutputFolder = 'MinwooBuild'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'BBAEBIUS.uproject'
$editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$build = Join-Path $Engine 'Build\BatchFiles\Build.bat'
$uat = Join-Path $Engine 'Build\BatchFiles\RunUAT.bat'
$surface = Join-Path $root 'Content\BBAEBIUS\Generated\M_ArenaVertex.uasset'
function Confirm-GameBuildStep([string] $Step) {
    if ($LASTEXITCODE -ne 0) { throw "$Step failed ($LASTEXITCODE)" }
}
Push-Location $root
try {
    if (!(Test-Path -LiteralPath "$root\Content\Headland\Cast\Littoral41\SK_Minwoo.uasset")) {
        & python -X utf8 Scripts/bring_minwoo.py
        Confirm-GameBuildStep 'Minwoo'
    }
    if ($ReuseCook) {
        # Only valid for C++-only updates with the same target and cooked assets.
        $cooked="$root\Saved\Cooked\Windows\BBAEBIUS\Content"
        foreach ($file in 'Headland\Cast\Littoral41\SK_Minwoo.uasset','BBAEBIUS\Generated\Particles\NS_BladeSpark.uasset','BBAEBIUS\Generated\Stone\M_Pit_MetalHoned.uasset'){
            if (!(Test-Path -LiteralPath "$cooked\$file")){throw "Full cook required for $file"}
        }
    } else {
        & $build BBAEBIUSEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
        Confirm-GameBuildStep 'Editor'
        # init_unreal.py creates the source material during Python startup.
        & $editor $project -run=pythonscript -script=pass -CoreLimit=4 -nullrhi -unattended -nosplash -nosound -nop4 -stdout
        Confirm-GameBuildStep 'Material'
        if (!(Test-Path -LiteralPath $surface)) { throw 'Arena material was not generated' }
        & $editor $project -run=Cook -TargetPlatform=Windows -Map=/Engine/Maps/Entry "-CookDir=$root\Content\BBAEBIUS\Generated" "-CookDir=$root\Content\Headland" -unattended -nop4 -SkipZenStore -CoreLimit=4 -NoSplash -NoSound -stdout -NoCrashDialog -NoAssetRegistryCache -NoXGE
        Confirm-GameBuildStep 'Windows cook'
    }
    & $build BBAEBIUS Win64 Shipping "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
    Confirm-GameBuildStep 'Shipping'
    & $uat -WaitForUATMutex BuildCookRun "-project=$project" -NoP4 -unattended -platform=Win64 -clientconfig=Shipping -target=BBAEBIUS -skipbuildeditor -skipcook -stage -pak -iostore -compressed -package -archive "-archivedirectory=$root\$OutputFolder" -nodebuginfo -utf8output
    Confirm-GameBuildStep 'Archive'
    $exe = Join-Path $root "$OutputFolder\Windows\BBAEBIUS.exe"
    if (!(Test-Path -LiteralPath $exe)) { throw 'Missing game executable' }
    Copy-Item -LiteralPath "$root\Docs\플레이 안내.txt" -Destination "$root\$OutputFolder\Windows\플레이 안내.txt"
    if ($Verify) {
        $qa = Join-Path $root ('Saved\GameTest-' + (Get-Date -Format yyyyMMdd-HHmmss))
        $flags = '-ArenaTest -UseFixedTimeStep -FPS=60 -RenderOffscreen -Unattended -Windowed -ResX=1440 -ResY=810 -NoSplash -NoCrashDialog -UserDir="' + $qa + '"'
        $test = Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
        if ($test.ExitCode -ne 0) { throw "Test exited with $($test.ExitCode)" }
        foreach ($shot in 'Title','Duel','Pause','Attack','Combat','Reward','Crown','Threat','Landing','Defeat','Sparks') {
            if (!(Test-Path -LiteralPath "$qa\Saved\$shot.png")) { throw "Missing screenshot $shot" }
        }
        if (!(Select-String -Path "$qa\Saved\Result.txt" -Pattern '^run=PASS')) { throw 'Campaign test failed' }
        $test = Start-Process -FilePath $exe -ArgumentList ($flags.Replace('-ArenaTest','-ArenaInputTest')) -WindowStyle Hidden -Wait -PassThru
        if ($test.ExitCode -ne 0 -or !(Select-String -Path "$qa\Saved\Controller.txt" -Pattern '^input=PASS')) { throw 'Controller test failed' }
        Write-Host "Test capture folder $qa\Saved"
    }
    $zip = Join-Path $root "$OutputFolder\BBAEBIUS-Win64.zip"
    Compress-Archive -Path "$root\$OutputFolder\Windows\*" -DestinationPath $zip -CompressionLevel Fastest -Force
    Get-FileHash -LiteralPath $zip
    Write-Host "Ready $exe"
} finally {
    Pop-Location
}
