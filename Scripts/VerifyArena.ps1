param(
    [string]$Windows = (Join-Path $PSScriptRoot '..\Packaged\Windows'),
    [string]$LogRoot = (Join-Path $PSScriptRoot '..\Saved\Verification'),
    [switch]$Record
)
$ErrorActionPreference='Stop'
$App=(Resolve-Path -LiteralPath (Join-Path $Windows 'BBAEBIUS.exe')).Path
$Save=Join-Path $Windows 'BBAEBIUS\Saved'
New-Item -Path $LogRoot -ItemType Directory -Force | Out-Null
$LogRoot=(Resolve-Path -LiteralPath $LogRoot).Path
function Invoke-ArenaCheck([string]$Mode, [string]$EndMarker) {
    $Log=Join-Path $LogRoot ($Mode+'.log')
    $Options=@("-$Mode",'-RenderOffscreen','-windowed','-unattended','-nosplash','-noVSync','-nosound','-NoSteam',("-abslog="+'"'+$Log+'"'))
    if ($Mode -eq 'ArenaReel') {
        $Options+=@('-ResX=1920','-ResY=1080','-UseFixedTimeStep','-FPS=30')
    } elseif ($Mode -in 'ArenaVerify','ArenaInjury','ArenaViewTest') {
        $Options+=@('-ResX=1920','-ResY=1080','-UseFixedTimeStep','-FPS=60')
    } else {
        $Options+=@('-ResX=1280','-ResY=720')
    }
    $Started=Get-Date
    $Process=Start-Process -FilePath $App -ArgumentList $Options -WindowStyle Hidden -PassThru -Wait
    $Data=Get-Content -LiteralPath $Log -Raw
    if ($Process.ExitCode -ne 0 -or $Data -notmatch $EndMarker -or $Data -match 'Fatal error:|: Error:|Ensure condition failed:') {
        throw "Game check failed. Inspect $Log"
    }
    if ($Mode -eq 'ArenaVerify') {
        if ([regex]::Matches($Data,'IMPACT bodies=15 sim=1').Count -lt 6) {throw 'Missing Chaos transition'}
        $Fall=[regex]::Match($Data,'CHAOS DROP hip=([0-9.]+)')
        if (!$Fall.Success -or [double]$Fall.Groups[1].Value -gt 60){throw 'Pelvis did not descend'}
        foreach ($Frame in 0..8){
            $Name='Arena{0:D2}.png' -f $Frame
            if(!(Test-Path -LiteralPath (Join-Path $Save $Name)) -or (Get-Item -LiteralPath (Join-Path $Save $Name)).LastWriteTime -lt $Started){throw "Missing $Name"}
        }
    }
    if ($Mode -eq 'ArenaInputTest' -and $Data -notmatch 'ARENA_INPUT paused=1 mute=1 sens=4 focused=1 zone=1 hits=1 .*veteran=1'){
        throw 'Controller test failed'
    }
    if ($Mode -eq 'ArenaViewTest') {
        $Rows=[regex]::Matches($Data,'VIEW frame=(\d+) .+')
        if ($Rows.Count -ne 10 -or $Data -match 'VIEW frame=.+locked=1'){throw 'Unexpected lock or missed view'}
        foreach($Pattern in '53 .+guard=1 parry=0\.[1-9]','69 .+guard=1 parry=0\.000','88 first=1',
            '115 .+yaw=1\.2100','146 .+pitch=0\.4400','178 first=0 side=-1','198 .+distance=420','220 first=0 side=1 distance=248'){
            if($Data -notmatch ("VIEW frame="+$Pattern)){throw "Unexpected view or guard $Pattern"}
        }
        foreach($Row in $Rows){
            $Shot=Get-Item -LiteralPath (Join-Path $Save ("View"+$Row.Groups[1].Value+".png"))
            if($Shot.LastWriteTime -lt $Started -or $Shot.Length -lt 10000){throw "Missing frame $Shot"}
        }
    }
    if ($Mode -eq 'ArenaTour') {
        foreach ($Flag in 'COURSE linked=1','GALLERY spectators=[1-9][0-9]{3} sectors=22','COAT roots=15430 wet=1 tail=1','SEPARATE bone=foot_r'){
            if ($Data -notmatch $Flag){throw "Field test missing $Flag"}
        }
        foreach ($Frame in 20,48,87,134,173,214,240,268,337,375,435,472,540){
            $Shot=Join-Path $Save "Tour$Frame.png"
            if (!(Test-Path -LiteralPath $Shot) -or (Get-Item -LiteralPath $Shot).LastWriteTime -lt $Started){throw "Missing $Shot"}
        }
    }
    if ($Mode -eq 'ArenaInjury') {
        if($Data -notmatch 'INJURY_PARTS frame=210 pieces=3' -or $Data -notmatch 'INJURY_PARTS frame=344 pieces=1'){
            throw 'Detached segment test failed'
        }
        if([regex]::Matches($Data,'SEPARATE bone=.* body=1').Count -ne 4){throw 'Loose body physics failed'}
    }
    Write-Output "$Mode passed"
}
Invoke-ArenaCheck 'ArenaVerify' 'ARENA_VERIFY_END'
Invoke-ArenaCheck 'ArenaViewTest' 'ARENA_VIEW_END'
Invoke-ArenaCheck 'ArenaInputTest' 'ARENA_INPUT_END title=0 paused=0'
Invoke-ArenaCheck 'ArenaInjury' 'ARENA_INJURY_END hero=0 other=0'
Invoke-ArenaCheck 'ArenaTour' 'ARENA_TOUR_END prone=1 crawl=1'
if($Record){
    Invoke-ArenaCheck 'ArenaReel' 'ARENA_CAPTURE_END'
    $Frames=Join-Path $Save 'Reel'
    $Clip=Join-Path $LogRoot 'BBAEBIUS.mp4'
    & ffmpeg -v error -y -framerate 30 -i (Join-Path $Frames '%05d.png') -f s16le -ar 24000 -ac 1 -i (Join-Path $Frames 'Soundtrack.pcm') -c:v libx264 -threads 4 -crf 16 -preset fast -pix_fmt yuv420p -c:a aac -b:a 128k -shortest -movflags +faststart $Clip
    if($LASTEXITCODE){throw 'Video encoding failed'}
}
