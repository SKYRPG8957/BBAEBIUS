# Run two packaged Development instances against loopback only. Never start
# this harness on the shared game port or write transient test codes to stdout.
param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [ValidateRange(1024,65535)][int]$Port=28752
)
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath $Executable).Path
if((Split-Path -Leaf $exe) -ne "BBAEBIUS.exe" -or
    (Split-Path -Leaf (Split-Path -Parent $exe)) -ne "Win64" -or $Port -eq 27816){
    throw "Use a staged Win64 Development executable and a separate loopback port."
}
$folder=Join-Path $PSScriptRoot "../Saved/Perf/MP52/Twin-$((Get-Date).ToString('yyyyMMdd-HHmmss-fff'))"
$dest=(New-Item -ItemType Directory -Path $folder).FullName
(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash | Set-Content (Join-Path $dest 'game.sha256')
$code=Get-Random -Minimum 100000 -Maximum 1000000
$instances=@{}
$patterns='ARENA_ROOM listening|ARENA_ROOM twin|ARENA_ROOM_END|Fatal error|Unhandled Exception|Assertion failed|Ensure condition failed'
foreach($side in @("Host","Guest")){
    $log=Join-Path $dest "$side.log"
    $options="-ArenaRoomTest=Twin$side -RoomPort=$Port -RoomTestCode=$code -nullrhi -nosound -ArenaNoDLSS -ArenaFast -unattended -nosplash -NoSteam -CoreLimit=5 -NoCrashDialog -NoCrashReportClient -abslog=""$log"" -ExecCmds=""t.MaxFPS 60"""
    $instances[$side]=Start-Process -FilePath $exe -WorkingDirectory (Split-Path -Parent $exe) -ArgumentList $options -WindowStyle Hidden -PassThru
    $until=(Get-Date).AddSeconds(95)
    while((Get-Date) -lt $until -and !$instances[$side].HasExited){
        if((Test-Path $log) -and (Select-String -LiteralPath $log -Pattern "ARENA_ROOM listening mode=Twin$side" -Quiet)){break}
        Start-Sleep -Milliseconds 250
    }
    if($instances[$side].HasExited -or (Get-Date) -ge $until){throw "$side failed to start"}
}
$bad=$false
$results=@{}
foreach($side in @("Host","Guest")){
    $log=Join-Path $dest "$side.log"
    $p=$instances[$side]
    if(!$p.WaitForExit(205000)){throw "Loopback $side timed out"}
    $summary=@(Select-String -LiteralPath $log -Pattern $patterns | ForEach-Object {$_.Line} | Where-Object {$_ -notmatch 'RoomTestCode'})
    $summary
    if($p.ExitCode -ne 0 -or !($summary -match "ARENA_ROOM_END mode=Twin$side ok=1 .*round=2 hit=1 contact=1 .*returned=1") -or
        ($summary -match "Fatal error|Unhandled Exception|Assertion failed|Ensure condition failed")){$bad=$true}
    $results[$side]=@($summary | Where-Object {$_ -match "ARENA_ROOM twin round="} | ForEach-Object {$_ -replace '^.*ARENA_ROOM twin ',''})
}
if($results.Host.Count -ne 2 -or $results.Guest.Count -ne 2 -or
   $results.Host[0] -notmatch '^round=1 weather=1 ' -or $results.Host[1] -notmatch '^round=2 weather=2 ' -or
   ($results.Host -join '|') -ne ($results.Guest -join '|')){$bad=$true}
if($bad){throw "Two-process match or rematch diverged. See $dest"}
"PASS two UE processes, discovery, two rounds, changed equipment, weather, verdict, hit points and time agree."
