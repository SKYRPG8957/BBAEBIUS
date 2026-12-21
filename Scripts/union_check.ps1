# Use an already isolated union run for each subsequent mode. The stage remains unchanged.
param(
    [Parameter(Mandatory)][string]$Trial,
    [string[]]$Modes=@('ArenaGuardStudy','ArenaVerify','ArenaViewTest','ArenaGateTest'),
    [ValidateRange(0,14)][int]$Style=14
)
$ErrorActionPreference='Stop'
$d=(Resolve-Path -LiteralPath $Trial).Path
$binary="$d/Windows/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
$hash=(Get-FileHash $binary).Hash
$names=@{
    ArenaRangeStudy=@('Range','ARENA_GUARD_END')
    ArenaCaptionStudy=@('Caption','ARENA_HAND_END')
    ArenaHandStudy=@('Hand','ARENA_HAND_END')
    ArenaGuardStudy=@('Guard','ARENA_GUARD_END')
    ArenaVerify=@('ArenaVerify','ARENA_VERIFY_END')
    ArenaViewTest=@('View','ARENA_VIEW_END')
    ArenaGateTest=@('Gate','ARENA_GATE_END')
    ArenaFootStudy=@('Feet','ARENA_FEET_END')
    ArenaPortraitStudy=@('Portrait','ARENA_PORTRAIT_END')
    ArenaInputTest=@('ArenaInputTest','ARENA_INPUT_END title=0 paused=0')
    ArenaInjury=@('ArenaInjury','ARENA_INJURY_END hero=0 other=0')
}
foreach($mode in $Modes){
    if(!$names.ContainsKey($mode)){throw $mode}
    if($hash -ne (Get-FileHash $binary).Hash){throw 'Executable changed'}
    $name,$marker=$names[$mode]
    $target=Join-Path $d ("Study-$name-"+(Get-Date -Format yyyyMMdd-HHmmss))
    $user=if($mode -eq 'ArenaVerify'){"$target/$mode"}else{"$target/Test"}
    New-Item -ItemType Directory -Path $target | Out-Null
    $log="$target/$name.log"
    Write-Output $target
    $flags="-$mode -RenderOffscreen -Windowed -NoVSync -NoSplash -Unattended -NoCrashDialog -UseFixedTimeStep -FPS=60 -ResX=1280 -ResY=720 -UserDir=`"$user`" -abslog=`"$log`""
    if($mode -ne 'ArenaGateTest'){$flags+=' -NoSound'}
    if($mode -eq 'ArenaVerify'){$flags+=" -PilotStyle=$Style"}
    $app=Start-Process -FilePath "$d/Windows/BBAEBIUS.exe" -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait
    $text=Get-Content $log -Raw
    if($app.ExitCode -or $text -match ': Error:|Fatal error:|Ensure condition failed:' ){throw $log}
    foreach($required in $marker,'LogExit: Exiting.','CLOSE_FOLEY ready=1','FORUM_SOUND ready=1','AUDIENCE posed_profiles=12 clips=6 samples=24 lods=4','ARENA_READY wait=','CAST_GAZE outfit=-1 ready=1'){
        if(!$text.Contains($required)){throw "$required ($log)"}
    }
    Set-Content -Path "$target/Build.txt" -Value $hash -Encoding ascii
    if($mode -eq 'ArenaGuardStudy'){python -B "$PSScriptRoot/../Tests/guard_study.py" $target;if($LASTEXITCODE){throw 'guard'}}
    if($mode -eq 'ArenaViewTest'){python -B "$PSScriptRoot/../Tests/field_view.py" $target;if($LASTEXITCODE){throw 'view'}}
    if($mode -eq 'ArenaGateTest'){python -B "$PSScriptRoot/../Tests/field_gate.py" $target;if($LASTEXITCODE){throw 'gate'}}
    if($mode -eq 'ArenaVerify'){
        Select-String $log -Pattern 'Arena verify |RIVAL checkpoint=7'|ForEach-Object {$_.Line}
    }
}
