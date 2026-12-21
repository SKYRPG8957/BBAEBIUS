# Take every study against the same executable and sound bank. Keep trial data isolated.
[CmdletBinding()]
param(
  [string]$Copy='MinwooBuild/ArcadeTest',
  [string[]]$Modes=@('Guard','Portrait','Gate','View','Plant','PlantRef','Campaign'),
  [ValidateRange(0,14)][int]$PilotStyle=4
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Push-Location $root
try{
  $d=(Resolve-Path -LiteralPath $Copy).Path
  $binary="$d/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
  $id=(Get-FileHash $binary).Hash
  $jobs=@{
    Guard=@('ArenaGuardStudy','Guard','Guard','ARENA_GUARD_END')
    Portrait=@('ArenaPortraitStudy','Portrait','Portrait','ARENA_PORTRAIT_END')
    Plant=@('ArenaFootStudy','Feet','Plant','ARENA_FEET_END')
    PlantRef=@('ArenaFootStudy -OriginalFeet','Feet','PlantRef','ARENA_FEET_END')
    View=@('ArenaViewTest','View','ViewCheck','ARENA_VIEW_END')
    Gate=@('ArenaGateTest','Gate','GateCheck','ARENA_GATE_END')
  }
  foreach($mode in $Modes){
    if($id -ne (Get-FileHash $binary).Hash){throw 'Build changed'}
    if($mode -eq 'Campaign'){
        & "$PSScriptRoot/verify_field.ps1" -Stage AudienceStage -Copy $Copy -Steel -SkipBuild -PressureTest -PilotStyle $PilotStyle *> Saved/SteelVerify.log
        $trial=(Select-String -Path Saved/SteelVerify.log -Pattern '^Ready (.+)\\Windows\\BBAEBIUS.exe$').Matches[0].Groups[1].Value
        $trial|Set-Content Saved/SteelRun.txt
        & "$PSScriptRoot/field_tour.ps1" -Run $trial *> Saved/SteelTour.log
        & "$PSScriptRoot/field_kinetics.ps1" -Run $trial *> Saved/SteelKinetics.log
        continue
    }
    if(!$jobs.ContainsKey($mode)){throw $mode}
    $flag,$log,$tag,$end=$jobs[$mode]
    $run=Join-Path $d ("Steel$mode-"+(Get-Date -Format yyyyMMdd-HHmmss))
    $win=Join-Path $run Windows
    & robocopy "$d/AudienceStage" $win /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
    if($LASTEXITCODE -ge 8){throw 'Stage copy failed'}
    Copy-Item Saved/Steel/Close.fol "$win/BBAEBIUS/Close.fol"
    Copy-Item $binary "$win/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
    $flags="-$flag -RenderOffscreen -Windowed -NoVSync -NoSplash -Unattended -NoCrashDialog -UseFixedTimeStep -FPS=60 -ResX=1600 -ResY=900 -UserDir=`"$run/Test`" -abslog=`"$run/$log.log`""
    if($mode -ne 'Gate'){$flags+=" -NoSound"}
    $game=Start-Process -FilePath "$win/BBAEBIUS.exe" -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
    $read=Get-Content "$run/$log.log" -Raw
    if($game.ExitCode -or !$read.Contains($end) -or !$read.Contains('LogExit: Exiting.') -or $read -match 'Fatal error:|: Error:|Ensure condition failed:'){throw $run}
    $run|Set-Content "Saved/Steel$tag.txt"
    Write-Output $run
    if($mode -eq 'Guard'){
        python -B Tests/guard_study.py $run
        if($LASTEXITCODE){throw 'Guard probe failed'}
    }
  }
}finally{Pop-Location}
