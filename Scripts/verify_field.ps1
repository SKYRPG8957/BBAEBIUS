# Build an isolated integration copy prepared with strand_patch.py --dress.
# Pass a matching staged Development build and a local snapshot, never the live field checkout.
param(
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine',
    [string]$Copy='MinwooBuild\FieldTest',
    [ValidateSet("Windows","GalleryStage","MotionStage","AudienceStage")][string]$Stage="Windows",
    [ValidateRange(0,14)][int]$PilotStyle=0,
    [string]$ResumeFinalLoss,
    [switch]$PressureTest,
    [switch]$Steel,
    [switch]$SkipBuild
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$test=(Resolve-Path -LiteralPath (Join-Path $root $Copy)).Path
$project=(Resolve-Path -LiteralPath "$test\BBAEBIUS\BBAEBIUS.uproject").Path
if (!(Test-Path "$test\BBAEBIUS\Source\BBAEBIUS\FieldDress.inl")) {throw 'Missing integrated cloth'}
if (!$SkipBuild -and !$ResumeFinalLoss) {
    & "$Engine\Build\BatchFiles\Build.bat" BBAEBIUS Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=2 -NoUBA
    if ($LASTEXITCODE) { throw "Field build failed $LASTEXITCODE" }
}
$modes='ArenaVerify','ArenaInputTest','ArenaInjury'
if($ResumeFinalLoss){
    $trial=(Resolve-Path -LiteralPath $ResumeFinalLoss).Path
    if((Split-Path $trial -Parent) -ne $test){throw 'Different project'}
    $windows=Join-Path $trial 'Windows'
    $exe=Join-Path $windows 'BBAEBIUS.exe'
    $binary='BBAEBIUS/Binaries/Win64/BBAEBIUS.exe'
    if((Get-FileHash "$windows/$binary").Hash -ne (Get-FileHash "$test/$binary").Hash){throw 'Binary changed'}
    $log=Join-Path $trial 'ArenaVerify.log'
    $data=Get-Content -LiteralPath $log -Raw
    if($data -match 'Fatal error:|: Error:|Ensure condition failed:' -or !$data.Contains('LogExit: Exiting.')){throw 'Invalid exit'}
    if($PressureTest){
        & python -B "$PSScriptRoot/field_results.py" $log --pressure
    }else{
        & python -B "$PSScriptRoot/field_results.py" $log --defeat
    }
    if($LASTEXITCODE){throw 'Missing final defeat'}
    $modes='ArenaInputTest','ArenaInjury'
}else{
    $trial=Join-Path $test ('Run-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
    $windows=Join-Path $trial 'Windows'
    & robocopy "$test\$Stage" $windows /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) {throw "Staged package copy failed $LASTEXITCODE"}
    if(Test-Path "$test/BBAEBIUS/Source/BBAEBIUS/CloseFoley.h"){
        $bank=if($Steel){'Steel'}else{'Foley'}
        Copy-Item "$root/Saved/$bank/Close.fol" "$windows/BBAEBIUS/Close.fol"
    }
    $exe="$windows\BBAEBIUS.exe"
    Copy-Item -LiteralPath "$test\BBAEBIUS\Binaries\Win64\BBAEBIUS.exe" -Destination "$windows\BBAEBIUS\Binaries\Win64\BBAEBIUS.exe"
}
foreach($mode in $modes){
    $log=Join-Path $trial "$mode.log"
    $user=Join-Path $trial $mode
    $flags="-$mode -NoSplash -Unattended -NoCrashDialog -RenderOffscreen -NoSound -UseFixedTimeStep -FPS=60 -NoVSync -windowed -ResX=1600 -ResY=900 -UserDir=`"$user`" -abslog=`"$log`""
    if(!$Steel -and (Test-Path "$windows/BBAEBIUS/Close.fol")){$flags+=" -logPSO"}
    if($mode -eq 'ArenaVerify' -and $PilotStyle){$flags+=" -PilotStyle=$PilotStyle"}
    $run=Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait
    if($run.ExitCode -ne 0 -or !(Test-Path -LiteralPath $log)){throw "Exit $($run.ExitCode) in $mode"}
    $data=Get-Content -LiteralPath $log -Raw
    if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){ throw "Engine error in $log" }
    if($mode -eq 'ArenaVerify'){
        $options=@()
        if($PressureTest){$options=@("--pressure")}
        & python -B "$PSScriptRoot/field_results.py" $log @options
        if($LASTEXITCODE){throw "Invalid campaign in $log"}
        if($Stage -in "MotionStage","AudienceStage" -and
           !$data.Contains('MOTION BANK clips=21 frames=4574 bytes=686192')){throw 'Motion bank not loaded'}
    }
    if($mode -eq 'ArenaInputTest' -and !$data.Contains('ARENA_INPUT_END title=0 paused=0')){throw "Input failed $log"}
    if($mode -eq 'ArenaInjury' -and !$data.Contains('ARENA_INJURY_END hero=0 other=0')){throw "Injury failed $log"}
    if($Stage -eq 'AudienceStage' -and !$data.Contains('AUDIENCE posed_profiles=18 clips=4 samples=24')){
        throw "Crowd animation data missing in $log"
    }
    Write-Host "$mode completed $log"
}
Write-Host "Ready $exe"
