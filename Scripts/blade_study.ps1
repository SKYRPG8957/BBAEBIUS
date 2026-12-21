# Assemble a private test run after the native build has completed.
param(
    [string]$Copy='MinwooBuild/ArcadeTest',
    [ValidateSet('MotionStage','AudienceStage','Windows')][string]$Stage='MotionStage'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=(Resolve-Path (Join-Path $root $Copy)).Path
$run=Join-Path $project ('Blade-'+(Get-Date -Format yyyyMMdd-HHmmss))
$win=Join-Path $run 'Windows'
& robocopy "$project/$Stage" $win /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Stage copy failed'}
Copy-Item "$project/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe" "$win/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
$log="$run/BladeStudy.log"
$profile="$run/Test"
$flags="-ArenaBladeStudy -RenderOffscreen -Windowed -NoVSync -NoSplash -Unattended -NoCrashDialog -NoSound -UseFixedTimeStep -FPS=60 -ResX=1600 -ResY=900 -UserDir=`"$profile`" -abslog=`"$log`""
$game=Start-Process -FilePath "$win/BBAEBIUS.exe" -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Game exited $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){throw "Engine error $log"}
foreach($text in 'FIELD_STRANDS_UPLOAD_OK','WARHORSE back=','STUDY_END cases=24','MOTION BANK clips=21'){
    if(!$data.Contains($text)){throw "Missing $text"}
}
foreach($case in 0..23){
    foreach($frame in 26,29){
        $shot=Join-Path $profile "Saved/Blade${case}_$frame.png"
        if(!(Test-Path -LiteralPath $shot)){throw "Missing screenshot $shot"}
    }
}
& python -B "$PSScriptRoot/../Tests/blade_trials.py" $log
if($LASTEXITCODE){throw 'Invalid study'}
Write-Host "Verified $profile/Saved"
