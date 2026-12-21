# A .pak without an accompanying IoStore container is skipped by this build.
# Repack only the original non-container files into a new isolated copy.
param(
    [Parameter(Mandatory)][string]$CacheFolder,
    [string]$Stage='MinwooBuild/ArcadeTest/AudienceStage',
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine'
)
$ErrorActionPreference='Stop'
$cache=(Resolve-Path -LiteralPath $CacheFolder).Path
$pak="$Engine/Binaries/Win64/UnrealPak.exe"
$old=(Resolve-Path "$Stage/BBAEBIUS/Content/Paks/BBAEBIUS-Windows.pak").Path
$new=Join-Path $cache 'BBAEBIUS-Windows.pak'
if(Test-Path $new){throw 'Cache package already staged'}
$unpacked=Join-Path $cache ('Extract-'+(Get-Date -Format yyyyMMdd-HHmmss))
& $pak $old -extract $unpacked -Unattended *> "$cache/Unpack.log"
if($LASTEXITCODE){throw 'Staged file extraction failed'}
$entry='BBAEBIUS/Content/PipelineCaches/Windows/BBAEBIUS_PCD3D_SM6.stable.upipelinecache'
if(!(Test-Path "$unpacked/$entry")){throw 'Cook did not contain SM6 cache'}
Copy-Item "$cache/BBAEBIUS_PCD3D_SM6.stable.upipelinecache" "$unpacked/$entry" -Force
$files=foreach($f in Get-ChildItem $unpacked -File -Recurse){
    $relative=$f.FullName.Substring($unpacked.Length+1).Replace('\','/')
    '"'+$f.FullName+'" "../../../'+$relative+'"'
}
[IO.File]::WriteAllLines("$cache/Response.txt",[string[]]$files,[Text.UTF8Encoding]::new($false))
& $pak $new "-Create=$cache/Response.txt" -compress -Unattended *> "$cache/Repack.log"
if($LASTEXITCODE){throw 'UnrealPak create failed'}
& $pak $new -Test -Unattended *> "$cache/Integrity.log"
if($LASTEXITCODE){throw 'UnrealPak test failed'}
Write-Output $new
