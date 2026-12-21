# Create an isolated, matching UFS archive for the existing IoStore stage.
param(
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine',
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Name='MotionTest',
    [string]$Bank='Saved/FieldMotion/Content/Field/Movement.bin'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$trial=Join-Path $root "MinwooBuild/$Name"
$inputFile=(Resolve-Path -LiteralPath (Join-Path $root $Bank)).Path
$base=(Resolve-Path -LiteralPath "$trial/Windows").Path
$out=Join-Path $trial 'MotionStage'
if(Test-Path $out){throw "Existing motion stage $out"}
& python -B "$PSScriptRoot/../Tests/field_clips.py" $inputFile
if($LASTEXITCODE){throw 'Invalid movement bank'}
$tool=Join-Path $Engine 'Binaries/Win64/UnrealPak.exe'
$rel='BBAEBIUS/Content/Paks/BBAEBIUS-Windows.pak'
$orig=Join-Path $base $rel
$target=Join-Path $out $rel
$contents=Join-Path $trial ('Unpacked-'+(Get-Date -Format 'yyyyMMdd-HHmmss'))
& $tool $orig -Extract $contents *> "$trial/Extract.log"
if($LASTEXITCODE -or !(Test-Path "$contents/BBAEBIUS/Content/Field/Heads.bin")){throw 'Cannot extract field archive'}
Copy-Item -LiteralPath $inputFile -Destination "$contents/BBAEBIUS/Content/Field/Movement.bin"
$list=Join-Path $trial 'Motion.txt'
$files=Get-ChildItem $contents -File -Recurse
$lines=foreach($item in $files){
    $key=$item.FullName.Substring($contents.Length+1).Replace('\','/')
    '"'+$item.FullName+'" "../../../'+$key+'"'
}
[IO.File]::WriteAllLines($list,[string[]]$lines,[Text.UTF8Encoding]::new($false))
& robocopy $base $out /E /XD Saved /XF BBAEBIUS-Motion_P.pak BBAEBIUS-Windows.pak /NFL /NDL /NJH /NJS /NP | Out-Null
if($LASTEXITCODE -ge 8){throw 'Failed to copy base stage'}
& $tool $target "-Create=$list" -compress *> "$trial/Repack.log"
if($LASTEXITCODE){throw 'Could not build new UFS archive'}
& $tool $target -Test *> "$trial/PakCheck.log"
if($LASTEXITCODE){throw 'Corrupt archive'}
$verified=$contents+'-Check'
& $tool $target -Extract $verified *> "$trial/ReExtract.log"
if($LASTEXITCODE){throw 'Could not inspect new archive'}
& python -B -c "import pathlib,sys,filecmp; a,b=map(pathlib.Path,sys.argv[1:]); files=[p.relative_to(a) for p in a.rglob('*') if p.is_file()]; assert len(files)==len([p for p in b.rglob('*') if p.is_file()]); assert all(filecmp.cmp(a/p,b/p,shallow=False) for p in files); print(len(files),'archive entries match byte-for-byte')" $contents $verified
if($LASTEXITCODE){throw 'Archive comparison failed'}
Get-FileHash $target,$inputFile
