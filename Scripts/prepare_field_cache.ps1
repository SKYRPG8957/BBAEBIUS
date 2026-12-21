# Convert recordings made against the same staged content into an isolated copy of the cooked package.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Recording,
    [string]$Cook='MinwooBuild/ArcadeTest',
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine'
)
$ErrorActionPreference='Stop'
$projectRoot=(Resolve-Path -LiteralPath "$Cook/BBAEBIUS").Path
$project=Join-Path $projectRoot 'BBAEBIUS.uproject'
$editor=Join-Path $Engine 'Binaries/Win64/UnrealEditor-Cmd.exe'
$pack=Join-Path $Engine 'Binaries/Win64/UnrealPak.exe'
$source=(Resolve-Path $Recording).Path
$records=@(Get-ChildItem $source -File -Recurse -Filter '*.rec.upipelinecache'|Where-Object {$_.Name -match 'PCD3D_SM6' -and $_.Length -gt 208})
if(!$records.Count){throw 'No recorded Windows SM6 graphics pipelines'}
$keys=@(Get-ChildItem "$projectRoot/Saved/Shaders/PCD3D_SM6" -Filter '*.shk')
if($keys.Count -lt 2){throw 'Missing cooked shader keys'}
$base="$Cook/AudienceStage/BBAEBIUS/Content/Paks"
foreach($ext in 'pak','utoc','ucas'){
    $file="BBAEBIUS-Windows.$ext"
    if((Get-FileHash "$source/Windows/BBAEBIUS/Content/Paks/$file").Hash -ne (Get-FileHash "$base/$file").Hash){
        throw "Cook and recording content differ for $file"
    }
}
$dest=Join-Path (Resolve-Path "$PSScriptRoot/../Saved").Path ('FieldPSO-'+(Get-Date -Format yyyyMMdd-HHmmss))
New-Item -Path $dest -ItemType Directory|Out-Null
foreach($item in $records+$keys){Copy-Item -LiteralPath $item.FullName -Destination $dest}
$stem='BBAEBIUS_PCD3D_SM6'
$stable="$dest/Field-$stem.spc"
$cache="$dest/$stem.stable.upipelinecache"
$common=@($project,'-run=ShaderPipelineCacheTools','-Unattended','-nop4','-nosplash','-NullRHI','-NoSound','-nosavelayout','-NoCrashDialog')
& $editor @common expand "$dest/*.rec.upipelinecache" "$dest/*.shk" $stable "-abslog=$dest/Expand.log" *> "$dest/Expand.out"
if($LASTEXITCODE -or !(Test-Path $stable)){throw "PSO expansion failed. See $dest/Expand.log"}
& $editor @common build $stable "$dest/*.shk" $cache "-abslog=$dest/Build.log" *> "$dest/Build.out"
if($LASTEXITCODE -or !(Test-Path $cache) -or (Get-Item $cache).Length -le 208){throw "PSO build failed. See $dest/Build.log"}
& "$PSScriptRoot/cache_pak.ps1" -CacheFolder $dest -Stage "$Cook/AudienceStage"
