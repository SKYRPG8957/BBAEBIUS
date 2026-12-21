# Import only the compiled Development data, project settings and C++ source
# required for an isolated field test. Do not edit either original project.
param(
    [Parameter(Mandatory)][string]$Field,
    [Parameter(Mandatory)][string]$Windows,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Name='FieldTest',
    [switch]$Contact
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=(Resolve-Path -LiteralPath $Field).Path
$package=(Resolve-Path -LiteralPath $Windows).Path
if (!(Test-Path -LiteralPath "$source\Source\BBAEBIUS\Performer.inl")) {throw 'Missing field source'}
if (!(Test-Path -LiteralPath "$package\BBAEBIUS\Binaries\Win64\BBAEBIUS.exe")) {throw 'Use a matching Windows Development stage'}
$relative="MinwooBuild/$Name/BBAEBIUS"
$dest=Join-Path $root "MinwooBuild/$Name"
if (Test-Path -LiteralPath $dest){throw "Already exists $dest"}
$snapshot=Join-Path $root $relative
New-Item -ItemType Directory -Path $snapshot | Out-Null
foreach($file in 'Source','Config','BBAEBIUS.uproject','AGENTS.md','README.md','GAME_DESIGN.md','Docs'){
    Copy-Item -LiteralPath "$source\$file" -Destination $snapshot -Recurse
}
if($Contact){
    foreach($file in 'EdgeRig.inl','Contact.h','Kinetics.inl'){
        if(!(Test-Path -LiteralPath "$snapshot/Source/BBAEBIUS/$file")){throw "Missing field file $file"}
    }
    & python -B "$PSScriptRoot/edge_patch.py" $snapshot
    if($LASTEXITCODE){throw 'Check the field contact solver version'}
    $edge=Join-Path $root 'Saved/Field-Edge.patch'
    & git -C $root apply --no-index "--directory=$relative" $edge
    if($LASTEXITCODE){throw 'Continuous contact patch failed'}
    & g++ -std=c++17 -Wall -Wextra -Werror -O2 -I "$snapshot/Source/BBAEBIUS" "$root/Tests/field_graze.cpp" -o "$dest/graze.exe"
    if($LASTEXITCODE){throw 'Contact test did not compile'}
    & "$dest/graze.exe"
    if($LASTEXITCODE){throw 'Contact test failed'}
}
if(Test-Path -LiteralPath "$source\Plugins"){
    & robocopy "$source\Plugins" "$snapshot\Plugins" /E /XD Intermediate /NFL /NDL /NJH /NJS /NP | Out-Null
    if($LASTEXITCODE -ge 8){throw 'Plugin copy failed'}
}
& python -X utf8 "$PSScriptRoot\strand_patch.py" $snapshot --dress --pilot
if($LASTEXITCODE){throw 'Source layout changed'}
$patch=Join-Path $root 'Saved\Field-Pilot.patch'
& git -C $root apply --no-index "--directory=$relative" $patch
if($LASTEXITCODE -or !(Test-Path -LiteralPath "$snapshot\Source\BBAEBIUS\FieldDress.inl")){throw 'Integration patch failed'}
& robocopy $package "$dest\Windows" /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Package copy failed'}
Get-FileHash -LiteralPath "$snapshot\Source\BBAEBIUS\ArenaMode.cpp",$patch
Write-Host "Ready $dest"
