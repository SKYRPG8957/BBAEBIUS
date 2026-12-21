param([Parameter(Mandatory)][string]$Run)
$ErrorActionPreference='Stop'
$trial=(Resolve-Path -LiteralPath $Run).Path
$exe=Join-Path $trial 'Windows\BBAEBIUS.exe'
$log=Join-Path $trial 'ArenaTour.log'
$profile=Join-Path $trial ('Tour-' + (Get-Date -Format yyyyMMdd-HHmmss))
$flags="-ArenaTour -RenderOffscreen -NoSplash -Unattended -Windowed -NoCrashDialog -NoSound -NoVSync -UseFixedTimeStep -FPS=60 -ResX=1920 -ResY=1080 -UserDir=`"$profile`" -abslog=`"$log`""
if(Test-Path "$trial/Windows/BBAEBIUS/Close.fol"){$flags+=" -logPSO"}
$game=Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Tour exited with $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
foreach($token in 'FIELD_STRANDS_UPLOAD_OK','WARHORSE back=','ARENA_TOUR_END prone=1 crawl=1'){
    if(!$data.Contains($token)){throw "Missing $token in $log"}
}
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){throw "Check $log"}
foreach($shot in 20,48,87,134,173,214,240,268,337,375,435,472,540){
    if(!(Test-Path -LiteralPath "$profile\Saved\Tour$shot.png")){throw "Missing frame $shot"}
}
Write-Host "Verified $profile\Saved"
