# Record gameplay from a verified, isolated UE 5.9 Development package.
param(
    [Parameter(Mandatory)][string]$Run,
    [ValidateRange(1,5)][int]$Stage=4,
    [int]$Width=1920,
    [int]$Height=1080
)
$ErrorActionPreference='Stop'
$runPath=(Resolve-Path -LiteralPath $Run).Path
$exe=Join-Path $runPath 'Windows/BBAEBIUS.exe'
if (!(Test-Path -LiteralPath $exe)) {throw 'Field executable missing'}
$base=Join-Path $runPath ("Reel"+$Stage+"-"+(Get-Date -Format 'yyyyMMdd-HHmmss'))
$log="$base.log"
$argsList="-ArenaReel -ReelStage=$Stage -NoSplash -RenderOffscreen -Unattended -Windowed -NoSound -NoVSync -NoCrashDialog -UseFixedTimeStep -FPS=30 -ResX=$Width -ResY=$Height -UserDir=`"$base`" -abslog=`"$log`""
$game=Start-Process -FilePath $exe -ArgumentList $argsList -WindowStyle Hidden -Wait -PassThru
if($game.ExitCode -ne 0){throw "Recording exited with $($game.ExitCode)"}
$data=Get-Content -LiteralPath $log -Raw
if($data -match 'Fatal error:|: Error:|Ensure condition failed:'){ throw "Check $log" }
if(!$data.Contains('FIELD_STRANDS_UPLOAD_OK')){throw 'Guide upload not confirmed'}
if($Stage -gt 1 -and !$data.Contains("FIELD_REEL stage=$Stage ")){throw 'Stage not selected'}
if($Stage -ge 4 -and !$data.Contains('WARHORSE back=')){throw 'Horse missing'}
if($data -notmatch 'ARENA_CAPTURE_END frames=(\d+)'){throw 'Recording incomplete'}
$frames=[int]$Matches[1]
$source=Join-Path $base 'Saved/Reel'
$sound=Join-Path $source 'Soundtrack.pcm'
if((Get-Item -LiteralPath $sound).Length -ne $frames*1600){throw 'PCM duration mismatch'}
if((Get-ChildItem $source -Filter '*.png').Count -ne $frames){throw 'Frame count mismatch'}
$movie=Join-Path $runPath "BBAEBIUS-Field-$Stage.mp4"
& ffmpeg -v error -y -framerate 30 -i (Join-Path $source '%05d.png') -f s16le -ar 24000 -ac 1 -i $sound -c:v libx264 -preset fast -crf 16 -threads 4 -pix_fmt yuv420p -c:a aac -b:a 128k -movflags +faststart -shortest $movie
if($LASTEXITCODE){throw 'Encoding failed'}
& ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration -of csv $movie
Write-Host "Video $movie"
