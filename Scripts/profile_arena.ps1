# Profile a fixed input sequence using wall-clock frame measurements from UE.
param([Parameter(Mandatory)][string]$Trial,
    [ValidateRange(720,2160)][int]$Height=1080,
    [switch]$Csv)
$ErrorActionPreference='Stop'
$d=(Resolve-Path -LiteralPath $Trial).Path
$exe="$d/Windows/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
$hash=(Get-FileHash $exe).Hash
$target=Join-Path $d ("Profile-$Height-"+(Get-Date -Format yyyyMMdd-HHmmss))
New-Item -ItemType Directory -Path $target | Out-Null
$width=[int][Math]::Round($Height*16/9)
$user="$target/Test"
$log="$target/Profile.log"
$flags="-ArenaVerify -PilotStyle=14 -RenderOffscreen -Windowed -NoVSync -NoSound -NoSplash -Unattended -NoCrashDialog -ResX=$width -ResY=$Height -ArenaCosts -UserDir=`"$user`" -abslog=`"$log`""
if($Csv){$flags+=" -csvCaptureFrames=1750 -csvGpuStats"}
Write-Output $target
$app=Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -PassThru -Wait
Write-Output "UE exited $($app.ExitCode)"
$data=Get-Content $log -Raw
if($app.ExitCode -or $data -match 'Fatal error:|: Error:|Ensure condition failed:' -or !$data.Contains('ARENA_VERIFY_END') -or !$data.Contains('LogExit: Exiting.')){throw "UE returned $($app.ExitCode), see $log"}
if($hash -ne (Get-FileHash $exe).Hash){throw 'Build changed during profile'}
$hash|Set-Content "$target/Build.txt" -Encoding ascii
& python -B "$PSScriptRoot/../Tests/profile_arena.py" $target
if($LASTEXITCODE){throw "Bad frame capture $target"}
