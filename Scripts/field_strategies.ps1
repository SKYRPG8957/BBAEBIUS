# Optional input study. The saved approach is for diagnostics only.
param([ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Name='ForumTest')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=(Resolve-Path (Join-Path $root "MinwooBuild/$Name")).Path
$run=Join-Path $project ('Strategy-'+(Get-Date -Format yyyyMMdd-HHmmss))
$win=Join-Path $run 'Windows'
& robocopy "$project/MotionStage" $win /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Stage copy failed'}
Copy-Item "$project/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe" "$win/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
$exe=Join-Path $win 'BBAEBIUS.exe'
$log="$run/Strategy.log"
$profile="$run/Test"
$flags="-ArenaVerify -TacticStudy -NullRHI -NoVSync -NoSplash -Unattended -NoCrashDialog -NoSound -UseFixedTimeStep -FPS=60 -UserDir=`"$profile`" -abslog=`"$log`""
$game=Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Game exited $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){throw "Engine error $log"}
if(!$data.Contains('TACTIC_END wins=')){throw "Study did not reach the last round. Inspect $log"}
Select-String $log -Pattern 'TACTIC_RESULT|TACTIC_END' | ForEach-Object Line
Write-Host "Study $log"
