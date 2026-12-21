# Run the field team's forced state studies against an isolated native package.
param([Parameter(Mandatory)][string]$Run)
$ErrorActionPreference='Stop'
$trial=(Resolve-Path -LiteralPath $Run).Path
$exe=Join-Path $trial 'Windows/BBAEBIUS.exe'
$log=Join-Path $trial 'ArenaKinetics.log'
$profile=Join-Path $trial ('Kinetics-' + (Get-Date -Format yyyyMMdd-HHmmss))
$flags="-ArenaKinetics -RenderOffscreen -NoSplash -Unattended -Windowed -NoCrashDialog -NoSound -NoVSync -UseFixedTimeStep -FPS=60 -ResX=1280 -ResY=720 -UserDir=`"$profile`" -abslog=`"$log`""
if(Test-Path "$trial/Windows/BBAEBIUS/Close.fol"){$flags+=" -logPSO"}
$game=Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Study exited with $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
foreach($token in 'FIELD_STRANDS_UPLOAD_OK','MOTION BANK clips=21 frames=4574','KINETICS_END frames=1485'){
    if(!$data.Contains($token)){throw "Missing $token in $log"}
}
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){throw "Check $log"}
foreach($scene in 0..8){
    foreach($shot in 18,35,47,55,70,89,110,123,139,156){
        $file='Study{0}_{1:D3}.png' -f $scene,$shot
        if(!(Test-Path -LiteralPath "$profile/Saved/$file")){throw "Missing $file"}
    }
}
& python -B "$PSScriptRoot/../Tests/field_study.py" $log
if($LASTEXITCODE){throw 'Study report failed'}
Write-Host "Verified $profile/Saved"
