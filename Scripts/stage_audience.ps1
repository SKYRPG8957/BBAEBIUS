# Build the prepared arena's own UE 5.9 materials and GPU-animated audience.
param(
    [Parameter(Mandatory)][string]$Field,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Name='ArcadeTest',
    [switch]$Resume,
    [string]$Crowd='Saved/CrowdStudy2/Content/Field/Crowd.bin',
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$copy=Join-Path $root "MinwooBuild/$Name"
$dir=Join-Path $copy 'BBAEBIUS'
$project=(Resolve-Path "$dir/BBAEBIUS.uproject").Path
$source=(Resolve-Path -LiteralPath $Field).Path
$bank=(Resolve-Path (Join-Path $root $Crowd)).Path
if(!(Test-Path "$source/Content/BBAEBIUS/Generated/M_Audience.uasset")){throw 'No audience material'}
if(!(Test-Path "$dir/Source/BBAEBIUS/LancePlane.inl")){throw 'Prepare a private field copy first'}
if(!$Resume){
    if((Test-Path "$dir/Content") -or (Test-Path "$copy/BeforeAudience")){throw 'Use a fresh copy'}
    & python -B "$root/Tests/field_audience.py" $bank
    if($LASTEXITCODE){throw 'Invalid crowd animation data'}
    $legacy=!(Select-String -LiteralPath "$dir/Source/BBAEBIUS/ArenaMode.cpp" -Pattern 'FAudience Gallery;' -Quiet)
    if($legacy){
        & python -B "$PSScriptRoot/seats_patch.py" $dir
        if($LASTEXITCODE){throw 'Recheck gallery layout'}
        $patch=Join-Path $root 'Saved/Field-Seats.patch'
        & git -C $root apply --check --no-index "--directory=MinwooBuild/$Name/BBAEBIUS" $patch
        if($LASTEXITCODE){throw 'Check the integrated gallery'}
    }
    Copy-Item -LiteralPath "$dir/Source" -Destination "$copy/BeforeAudience" -Recurse
    if($legacy){
        & git -C $root apply --no-index "--directory=MinwooBuild/$Name/BBAEBIUS" $patch
        if($LASTEXITCODE){throw 'Patch failed'}
    }
    New-Item -ItemType Directory -Path "$dir/Content"|Out-Null
    foreach($part in 'BBAEBIUS','Headland','Field','Python'){
            Copy-Item -LiteralPath "$source/Content/$part" -Destination "$dir/Content/$part" -Recurse
    }
    Copy-Item -LiteralPath $bank -Destination "$dir/Content/Field/Crowd.bin"
    Copy-Item -LiteralPath "$root/Saved/FieldMotion/Content/Field/Movement.bin" -Destination "$dir/Content/Field/Movement.bin"
}
if(!(Test-Path "$copy/BeforeAudience") -or !(Test-Path "$dir/Content/Field/Crowd.bin")){throw 'Missing audience snapshot'}
$env:UE_SKIP_UBT_SDK_SETUP='1'
foreach($target in 'BBAEBIUS','BBAEBIUSEditor'){
    & "$Engine/Build/BatchFiles/Build.bat" $target Win64 Development "-Project=$project" -WaitMutex -MaxParallelActions=2 -NoUBA
    if($LASTEXITCODE){throw "Compilation failed for $target"}
}
& "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -run=Cook -TargetPlatform=Windows -Map=/Engine/Maps/Entry "-CookDir=$dir/Content/BBAEBIUS/Generated" "-CookDir=$dir/Content/Headland" -unattended -nop4 -SkipZenStore -CoreLimit=4 -NoSplash -NoSound -stdout -NoCrashDialog -NoAssetRegistryCache -NoXGE
if($LASTEXITCODE){throw 'Cook failed'}
if(!(Test-Path "$dir/Saved/Cooked/Windows/BBAEBIUS/Content/BBAEBIUS/Generated/M_Audience.uasset")){throw 'Crowd shader was not cooked'}
& "$Engine/Build/BatchFiles/RunUAT.bat" -WaitForUATMutex BuildCookRun "-project=$project" -NoP4 -unattended -platform=Win64 -clientconfig=Development -target=BBAEBIUS -skipbuildeditor -skipcook -stage -pak -iostore -package -nodebuginfo -utf8output
if($LASTEXITCODE){throw 'Stage failed'}
$dest=Join-Path $copy 'AudienceStage'
& robocopy "$dir/Saved/StagedBuilds/Windows" $dest /E /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Stage copy failed'}
Write-Host "Stage $dest"
