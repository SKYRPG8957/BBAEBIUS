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
    $Options=@("-$Mode",'-RenderOffscreen','-windowed','-unattended','-nosplash','-noVSync','-nosound','-NoSteam','-CoreLimit=8','-NoCrashDialog','-NoCrashReportClient',("-abslog="+'"'+$Log+'"'))
    if ($Mode -eq 'ArenaReel') {
        $Options+=@('-ResX=1920','-ResY=1080','-UseFixedTimeStep','-FPS=30')
    } elseif ($Mode -in @('ArenaVerify','ArenaViewTest','ArenaInjury','ArenaSurvey','ArenaTechnicalTest','ArenaStoryCheck',
        'ArenaTour','ArenaGateTest','ArenaShieldTest','ArenaChapterTest','ArenaImpactCheck','ArenaShopTest','ArenaRingTest')) {
        $Options+=@('-ResX=1920','-ResY=1080','-UseFixedTimeStep','-FPS=60')
    } else {
        $Options+=@('-ResX=1280','-ResY=720')
    }
    if($Mode -in @('ArenaSectionTest','ArenaSurfaceCheck')){$Options+=@('-UseFixedTimeStep','-FPS=60')}
    if($Mode -in @('JournalWrite','JournalRead')){$Options+=("-ArenaJournalTest=$JournalId")}
    if($Mode -eq 'ArenaTeamTest'){$Options+='-ArenaFullBook'}
    $Started=Get-Date
    $Process=Start-Process -FilePath $App -ArgumentList $Options -WindowStyle Hidden -PassThru -Wait
    if(!(Test-Path -LiteralPath $Log) -or (Get-Item -LiteralPath $Log).LastWriteTime -lt $Started){throw "Missing fresh $Log"}
    $Data=Get-Content -LiteralPath $Log -Raw
    if ($Process.ExitCode -ne 0 -or $Data -notmatch $EndMarker -or $Data -match 'Fatal error:|: Error:|Ensure condition failed:|Default Material will be used in game|missing usage flag Nanite') {
        throw "Game check failed. Inspect $Log"
    }
    if($Mode -eq 'ArenaSurfaceCheck'){
        $Frames=[regex]::Matches($Data,'ARENA_SURFACE_RETURN case=1 step=([0-9]+) ')
        if(($Frames|ForEach-Object {$_.Groups[1].Value}) -join ',' -ne '0,1,2,3,4,5,6,7,8,9,10'){
            throw 'Spear contact or recovery missing'
        }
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
        foreach ($Flag in 'COURSE linked=1','GALLERY spectators=[1-9][0-9]{3,} sectors=22','COAT roots=15430 wet=1 tail=1','SEPARATE bone=foot_r'){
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
    $Required=@()
    if($Mode -eq 'ArenaDirectionTest'){
        foreach($N in 54,65,79,139,147,161,230,245,296,311,363,379){$Required+=('Direction{0:D3}.png' -f $N)}
    }
    if($Mode -eq 'JournalWrite'){
        foreach($N in 'Title','Modes','Lesson','Saved','Pause'){$Required+="Tests/Journal$JournalId/$N.png"}
    }
    if($Mode -eq 'JournalRead'){
        foreach($N in 'Continue','Slots','Resumed'){$Required+="Tests/Journal$JournalId/$N.png"}
    }
    if($Mode -eq 'ArenaSectionTest'){
        if([regex]::Matches($Data,'ARENA_PLANE .+physics=1 count=1').Count -ne 6){throw 'Incomplete cut capture'}
        if($Data -notmatch 'ARENA_COLLAPSE zone=0 duration=0\.342' -or $Data -notmatch 'ARENA_FALL_DONE case=5 fallen=1'){throw 'Blunt collapse skipped'}
        foreach($N in 7..9){
            if($Data -notmatch "ARENA_LOW_FALL case=$N "){throw "Missing low fall $N"}
        }
        foreach($N in 0..9){$Required+=('Section{0:D2}-40.png' -f $N)}
    }
    if($Mode -eq 'ArenaSurvey'){
        if($Data -notmatch 'ARENA_BED vertices=135185 triangles=261120' -or $Data -notmatch 'ARENA_SURVEY_END tracks=1 sky=1 stamps=[1-9]'){
            throw 'Detailed sand mesh, material or on-screen footprints missing'
        }
        $Required=@('Forum0042.png','Forum0102.png','Forum0154.png','Forum0203.png','Forum0255.png','Forum0311.png','Forum0361.png','Forum0411.png','Forum0461.png')
    }
    if($Mode -eq 'ArenaTechnicalTest'){
        foreach($Scenario in 'sand','rain','snow','parry','rival_hit','hero_hit','limp','lost_guard','balance','crawl','breath','chaos','sole','shoulder','loose_kick','loose_roll','loose_stop','sand_traces'){
            if($Data -notmatch "TECH_CHECK $Scenario pass=1"){throw "Missing $Scenario result"}
        }
        if($Data -notmatch 'ARENA_MOCAP clips=21 poses=4574'){throw 'Missing field motion library'}
        $Required=@('Trial0089.png','Trial0195.png','Trial0295.png','Trial0732.png','Trial1460.png','Trial1564.png','Trial1718.png','Trial1901.png')
    }
    if($Mode -eq 'ArenaStoryCheck'){
        $Gait=[regex]::Matches($Data,'ARENA_TREAD samples=(\d+) mean_cm=[0-9.]+ max_cm=([0-9.]+)')
        if(!$Gait.Count -or [int]$Gait[-1].Groups[1].Value -lt 256 -or [double]$Gait[-1].Groups[2].Value -gt 1.0){
            throw 'Missing or detached stirrups'
        }
        foreach($Case in 'story_menu','novicius','mounted_five','target_swap','retiarius_bridge','net','primus_palus','endless_sling'){
            if($Data -notmatch "CARD_CHECK $Case pass=1"){throw "Missing $Case result"}
        }
        $Required=@('Card0046.png','Card0192.png','Card0379.png','Card0439.png','Card0501.png','Card0586.png','Card0780.png')
    }
    if($Mode -eq 'ArenaTour'){
        foreach($Frame in 48,268,300){
            if($Data -notmatch "D2_WAVE frame=$Frame "){throw "Missing grandstand sample $Frame"}
        }
    }
    if($Mode -eq 'ArenaTeamTest'){
        foreach($Case in 'staged_movie','seal_grip','royal_seal','horn_gate','nine_shots','stereo_bank','horn_voice','central_start','movement_guard'){
            if($Data -notmatch "TEAM_CHECK $Case pass=1"){throw "Missing $Case"}
        }
        if($Data -notmatch 'ARENA_TEAM_END failures=0 book=8[12]\.'){throw 'Whole opening did not play'}
        $Required=1..12 | ForEach-Object {'Entry{0:D2}.png' -f $_}
    }
    if($Mode -eq 'ArenaShopTest'){
        foreach($Step in 'distance_guard','interact','browse','insufficient','paid','withdraw','door','second_bout','cancel','no_purchase','helm_shelf','fresh_screenshots'){
            if($Data -notmatch "SHOP_CHECK $Step pass=1"){throw "Missing armory step $Step"}
        }
        $Required=@(Get-ChildItem -LiteralPath (Join-Path $Save 'Armory') -Filter '*.png' -File |
            Where-Object {$_.LastWriteTime -ge $Started} | ForEach-Object {'Armory/'+$_.Name})
        if($Required.Count -ne 14 -or $Required -notcontains 'Armory/12_Helms.png'){throw 'Missing armory views'}
    }
    if($Mode -eq 'ArenaRingTest'){
        $Files=[regex]::Matches($Data,'RING_SHOT case=([A-Za-z0-9_-]+) ')
        $Required=@($Files | ForEach-Object { 'Ring/'+$_.Groups[1].Value+'.png' } | Sort-Object -Unique)
        if($Required.Count -ne 16){throw 'Missing ring views'}
    }
    if($Mode -eq 'ArenaChapterTest'){
        $Files=[regex]::Matches($Data,'CHAPTER_SHOT name=([A-Za-z0-9_-]+) ')
        $Required=@($Files | ForEach-Object { 'Chapters/'+$_.Groups[1].Value+'.png' } | Sort-Object -Unique)
        if($Required.Count -ne 17){throw 'Missing chapter or result'}
    }
    if($Mode -eq 'ArenaImpactCheck'){
        foreach($Case in 0..3){
            if($Data -notmatch "IMPACT_CASE case=$Case gameplay=1"){throw "Failed contact $Case"}
            $Required+=('Impact{0}_065.png' -f $Case)
        }
    }
    if($Mode -eq 'ArenaShieldTest'){
        foreach($Case in 0..3){
            if($Data -notmatch "SHIELD_RESULT case=$Case valid=1 nudge=1"){throw "Failed shield $Case"}
            $Required+=('Shield{0}_189.png' -f $Case)
        }
    }
    foreach($File in $Required){
        $Shot=Get-Item -LiteralPath (Join-Path $Save $File)
        if($Shot.LastWriteTime -lt $Started -or $Shot.Length -lt 8192){throw "Invalid $File"}
    }
    Write-Output "$Mode passed"
}
# Only a scratch journal in the staged build, and a fresh process for reading it.
$JournalId=Get-Random -Minimum 100000 -Maximum 99999999
if(Test-Path -LiteralPath (Join-Path $Save "Tests/Journal$JournalId")){throw 'Journal fixture already exists'}
Invoke-ArenaCheck 'JournalWrite' 'ARENA_JOURNAL pass=1 ok=1 .+film=1 gate=1 auto=1 manual=1 gold=173'
Invoke-ArenaCheck 'JournalRead' 'ARENA_JOURNAL pass=2 ok=1 .+film=0 gate=0 auto=1 manual=1 gold=173'
Invoke-ArenaCheck 'ArenaVerify' 'ARENA_VERIFY_END'
Invoke-ArenaCheck 'ArenaViewTest' 'ARENA_VIEW_END'
Invoke-ArenaCheck 'ArenaDirectionTest' 'ARENA_DIRECTION_END swings=5 hits=[1-5] failures=0'
Invoke-ArenaCheck 'ArenaSectionTest' 'ARENA_SECTIONS_END cases=10 failures=0'
Invoke-ArenaCheck 'ArenaSurfaceCheck' 'ARENA_SURFACE_END passed=2 resets=2 .*failures=0'
Invoke-ArenaCheck 'ArenaInputTest' 'ARENA_INPUT_END title=0 paused=0'
Invoke-ArenaCheck 'ArenaInjury' 'ARENA_INJURY_END hero=0 other=0'
Invoke-ArenaCheck 'ArenaTour' 'ARENA_TOUR_END prone=1 crawl=1'
Invoke-ArenaCheck 'ArenaSurvey' 'ARENA_SURVEY_END tracks=1 sky=1'
Invoke-ArenaCheck 'ArenaStoryCheck' 'ARENA_CARDS_END failures=0'
Invoke-ArenaCheck 'ArenaTechnicalTest' 'ARENA_TRIAL_END failures=0'
Invoke-ArenaCheck 'ArenaGateTest' 'ARENA_GATE_END entered=1 stop=1'
Invoke-ArenaCheck 'ArenaImpactCheck' 'ARENA_IMPACT_END gameplay_failures=0'
Invoke-ArenaCheck 'ArenaShieldTest' 'ARENA_SHIELD_END failures=0'
Invoke-ArenaCheck 'ArenaChapterTest' 'ARENA_CHAPTERS_END failures=0 shots=17'
Invoke-ArenaCheck 'ArenaRingTest' 'ARENA_RING_END failures=0 shots=16'
Invoke-ArenaCheck 'ArenaShopTest' 'ARENA_SHOP_END failures=0 shots=14 files=14'
Invoke-ArenaCheck 'ArenaTeamTest' 'ARENA_TEAM_END failures=0'
if($Record){
    Invoke-ArenaCheck 'ArenaReel' 'ARENA_CAPTURE_END'
    $Frames=Join-Path $Save 'Reel'
    $Clip=Join-Path $LogRoot 'BBAEBIUS.mp4'
    & ffmpeg -v error -y -framerate 30 -i (Join-Path $Frames '%05d.png') -f s16le -ar 24000 -ac 1 -i (Join-Path $Frames 'Soundtrack.pcm') -c:v libx264 -threads 4 -crf 16 -preset fast -pix_fmt yuv420p -c:a aac -b:a 128k -shortest -movflags +faststart $Clip
    if($LASTEXITCODE){throw 'Video encoding failed'}
}
