# Record the first in-engine bout, with the same procedural sound as play.
param(
    [string] $OutputFolder = 'MinwooBuild',
    [int] $Width = 1920,
    [int] $Height = 1080
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$run = Join-Path $root ('Saved\Reel-' + (Get-Date -Format yyyyMMdd-HHmmss))
$ffmpeg = (Get-Command ffmpeg -CommandType Application | Select-Object -First 1).Source
$exe = Join-Path $root "$OutputFolder\Windows\BBAEBIUS.exe"
$movie = Join-Path $root "$OutputFolder\BBAEBIUS-FirstDuel.mp4"
$flags = "-ArenaTest -ArenaReel -ArenaFilm -QuickCast -UseFixedTimeStep -FPS=60 -RenderOffscreen -Unattended -NoSound -Windowed -ResX=$Width -ResY=$Height -NoSplash -NoCrashDialog -UserDir=`"$run`""
$game = Start-Process -FilePath $exe -ArgumentList $flags -WindowStyle Hidden -Wait -PassThru
if ($game.ExitCode -ne 0) { throw "Capture failed $($game.ExitCode)" }
$source = Join-Path $run 'Saved'
$frames = Get-ChildItem -LiteralPath $source -Filter 'Frame*.png'
if ($frames.Count -lt 150 -or !(Test-Path -LiteralPath "$source\Reel.pcm")) {throw 'Incomplete capture'}
for ($i=0; $i -lt $frames.Count; $i++) {
    $frame = 'Frame{0:00000}.png' -f $i
    if (!(Test-Path -LiteralPath "$source\$frame")) { throw "Missing $frame" }
}
& $ffmpeg -hide_banner -loglevel error -y -framerate 30 -i "$source\Frame%05d.png" -f s16le -ar 24000 -ac 1 -i "$source\Reel.pcm" -c:v libx264 -preset fast -threads 4 -crf 16 -pix_fmt yuv420p -c:a aac -b:a 112k -movflags +faststart -shortest $movie
if ($LASTEXITCODE -ne 0) {throw 'Encoding failed'}
Write-Host "Rendered $($frames.Count) frames to $movie"
