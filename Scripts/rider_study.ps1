# Assemble a private test run after the native build has completed.
param(
    [string]$Copy='MinwooBuild/MotionTest',
    [ValidateSet('MotionStage','AudienceStage','Windows')][string]$Stage='MotionStage'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=(Resolve-Path (Join-Path $root $Copy)).Path
$run=Join-Path $project ('Rider-'+(Get-Date -Format yyyyMMdd-HHmmss))
$win=Join-Path $run 'Windows'
& robocopy "$project/$Stage" $win /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Stage copy failed'}
Copy-Item "$project/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe" "$win/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
$log="$run/RiderStudy.log"
$profile="$run/Test"
$flags="-ArenaVerify -RiderStudy -RenderOffscreen -Windowed -NoVSync -NoSplash -Unattended -NoCrashDialog -NoSound -UseFixedTimeStep -FPS=60 -ResX=1600 -ResY=900 -UserDir=`"$profile`" -abslog=`"$log`""
$game=Start-Process -FilePath "$win/BBAEBIUS.exe" -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Game exited $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){throw "Engine error $log"}
foreach($text in 'FIELD_STRANDS_UPLOAD_OK','WARHORSE back=','RIDER_STUDY_END hits=','MOTION BANK clips=21'){
    if(!$data.Contains($text)){throw "Missing $text"}
}
foreach($shot in 20,45,65,82,98,115,124,136,150,172,195,215,240){
    if(!(Test-Path "$profile/Saved/Clash$shot.png")){throw "Missing screenshot $shot"}
}
if($data -notmatch 'RIDER_MEASURE n=115 distance=[12]\.\d+ mounted=1 focus=1'){throw 'Did not enter melee range'}
if($data -notmatch 'RIDER_MEASURE n=240 distance=\S+ mounted=1 focus=0'){throw 'Free aim check failed'}
if($data -notmatch 'RIDER_STUDY_END hits=[1-9]'){throw 'No mounted contact'}
& python -B "$PSScriptRoot/../Tests/field_touches.py" $log
if($LASTEXITCODE){throw 'Invalid mounted contact'}
Write-Host "Verified $profile/Saved"
