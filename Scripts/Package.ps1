param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [string]$Destination = (Join-Path $PSScriptRoot '..\Packaged'),
    [string]$Headland='',
    [string]$RtxRoot='',
    [string]$FaceTask='',
    [string]$Python='python',
    [ValidateSet('Development','Shipping')][string]$Configuration='Development'
)
$ErrorActionPreference='Stop'
$Project=(Resolve-Path (Join-Path $PSScriptRoot '..\BBAEBIUS.uproject')).Path
$Root=Split-Path $Project
$Build=Join-Path $EngineRoot 'Build\BatchFiles\Build.bat'
$Uat=Join-Path $EngineRoot 'Build\BatchFiles\RunUAT.bat'
$Editor=Join-Path $EngineRoot 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Material=Join-Path $Root 'Content\BBAEBIUS\Generated\M_ArenaVertex.uasset'
$Generator=Join-Path $Root 'Content\Python\init_unreal.py'
$Performer=Join-Path $Root 'Content\Headland\Cast\Littoral41\SK_Minwoo.uasset'
if ($Headland) {
    $Source=(Resolve-Path -LiteralPath $Headland).Path
    Push-Location $Root
    try {
        & $Python -X utf8 Scripts/StageCast.py $Source
        if($LASTEXITCODE){throw 'Local performer staging failed'}
    } finally { Pop-Location }
}
if(!(Test-Path -LiteralPath $Performer)){throw 'Supply the local UE project with -Headland to stage licensed cast assets.'}
if(!$RtxRoot -and $Headland -and (Test-Path -LiteralPath (Join-Path $Source 'Plugins\RTX\DLSS\DLSS.uplugin'))){
    $RtxRoot=Join-Path $Source 'Plugins\RTX'
}
if($RtxRoot){
    foreach($Name in 'DLSS','StreamlineNGXCommon'){
        $Plugin=Join-Path $RtxRoot $Name
        $Target=Join-Path $Root ("Plugins\RTX\"+$Name)
        if(!(Test-Path -LiteralPath (Join-Path $Plugin "$Name.uplugin"))){throw "$Name missing from $RtxRoot"}
        if(!(Test-Path -LiteralPath $Target)){
            New-Item -ItemType Directory -Path $Target -Force | Out-Null
            Get-ChildItem -LiteralPath $Plugin -Exclude 'Intermediate','Saved' | ForEach-Object {
                if($_.Name -notin 'Intermediate','Saved'){Copy-Item -LiteralPath $_.FullName -Destination $Target -Recurse}
            }
        }
    }
}
foreach($Name in 'DLSS','StreamlineNGXCommon'){
    $Folder=Join-Path $Root "Plugins\RTX\$Name"
    if((Test-Path -LiteralPath $Folder) -and !(Test-Path -LiteralPath (Join-Path $Folder "$Name.uplugin"))){throw "Incomplete RTX plugin $Name"}
}
if(!(Test-Path -LiteralPath (Join-Path $Root 'Content\Field\Heads.bin'))){
    if(!$FaceTask){throw 'Supply private Content/Field/Heads.bin or -FaceTask and ArtSource/Faces.png. See Docs/FIELD.md'}
    & $Python (Join-Path $Root 'Scripts\SculptFaces.py') $FaceTask
    if($LASTEXITCODE){throw 'Face reconstruction failed'}
}
if(!(Test-Path -LiteralPath (Join-Path $Root 'Content\Field\Coat.bin'))){
    & $Python (Join-Path $Root 'Scripts\Coat.py')
    if($LASTEXITCODE){throw 'Coat generation failed'}
}
$Patina=Join-Path $Root 'Content\BBAEBIUS\Generated\M_Patina.uasset'
$Light=Join-Path $Root 'Content\BBAEBIUS\Generated\M_Cinders.uasset'
& $Build BBAEBIUSEditor Win64 Development "-Project=$Project" -WaitMutex -MaxParallelActions=4
if($LASTEXITCODE){throw "Editor build failed ($LASTEXITCODE)"}
if(!(Test-Path -LiteralPath $Material) -or !(Test-Path -LiteralPath $Patina) -or !(Test-Path -LiteralPath $Light)){
    & $Editor $Project -run=pythonscript "-script=$Generator" -nullrhi -unattended -nosplash -nosound -nop4 -stdout
    if($LASTEXITCODE -or !(Test-Path -LiteralPath $Material)){throw 'Material creation failed'}
}
function Initialize-ArenaAssets([string]$Script,[string[]]$Expected){
    $Folder=Join-Path $Root 'Content\BBAEBIUS\Generated'
    $Missing=$Expected | Where-Object {!(Test-Path -LiteralPath (Join-Path $Folder "$_.uasset"))}
    if(!$Missing){return}
    $Path=Join-Path $Root "Scripts\$Script.py"
    & $Editor $Project -run=pythonscript "-script=$Path" -nullrhi -unattended -nosplash -nosound -nop4 -stdout
    if($LASTEXITCODE){throw "$Script commandlet failed"}
    foreach($Name in $Expected){
        if(!(Test-Path -LiteralPath (Join-Path $Folder "$Name.uasset"))){throw "$Script did not create $Name"}
    }
}
Initialize-ArenaAssets 'BuildSoldier' @('SK_Levy')
Initialize-ArenaAssets 'ImportHorse' @('Warhorse\Warhorse\SkeletalMeshes\Warhorse','Warhorse\Warhorse\SkeletalMeshes\WarhorseGallop')
Initialize-ArenaAssets 'BuildWeather' @('M_WetHair','M_WetCoat')
Initialize-ArenaAssets 'BuildFaces' @('M_Course','M_Cast','Faces')
Initialize-ArenaAssets 'BuildGallery' @('M_Gallery','M_SkinShade','M_ClothShade')
& $Uat BuildCookRun "-project=$Project" -noP4 -platform=Win64 "-clientconfig=$Configuration" -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$Destination" -unattended -utf8output -NoCompileEditor -nocompile -WaitForUATMutex '-AdditionalCookerOptions=-SkipZenStore -CoreLimit=6' '-ubtargs=-WaitMutex -MaxParallelActions=3' -nodebuginfo
if($LASTEXITCODE){throw "Packaging failed ($LASTEXITCODE)"}
$Movie=Join-Path $Root 'Content\Movies\BbaebiusPrologue.mp4'
if(Test-Path -LiteralPath $Movie){
    if((Get-Item -LiteralPath $Movie).Length -lt 1024){throw 'Fetch the full prologue MP4 with Git LFS before packaging.'}
    # Electra opens a local file. Also support staging profiles that pack Movies into a container.
    $MovieFolder=Join-Path $Destination 'Windows\BBAEBIUS\Content\Movies'
    $StagedMovie=Join-Path $MovieFolder 'BbaebiusPrologue.mp4'
    if(!(Test-Path -LiteralPath $MovieFolder)){New-Item -ItemType Directory -Path $MovieFolder | Out-Null}
    if(!(Test-Path -LiteralPath $StagedMovie) -or (Get-FileHash -LiteralPath $StagedMovie).Hash -ne (Get-FileHash -LiteralPath $Movie).Hash){
        Copy-Item -LiteralPath $Movie -Destination $StagedMovie -Force
    }
}
Write-Output (Join-Path $Destination 'Windows\BBAEBIUS.exe')
