[CmdletBinding()]
param([switch]$Check)
$ErrorActionPreference='Stop'
$fw="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$compiler=Join-Path $fw 'csc.exe'
if(!(Test-Path $compiler)){throw '.NET Framework 4.8 x64 is required'}
$out=Join-Path $PSScriptRoot '../../Saved/Delivery/Release-1.2.2'

if($Check){$out=Join-Path $PSScriptRoot '../../Saved/Perf/Patina122/LauncherChecks'}
New-Item -Type Directory -Force -Path $out |Out-Null
$resource=$null
Push-Location $PSScriptRoot
try {
    if((Get-Item 'Art/Gate.png').Length -lt 50000){throw 'Pull the Git LFS image before building.'}
    $exe=Join-Path $out 'BBAEBIUS-Launcher.exe'
    $opts=@('/nologo','/platform:x64','/optimize+','/codepage:65001','/warn:4','/warnaserror+',
        "/out:$exe","/lib:$fw\WPF",'/r:PresentationCore.dll,PresentationFramework.dll,WindowsBase.dll,System.Xaml.dll',
        '/r:System.IO.Compression.dll,System.Windows.Forms.dll,System.Drawing.dll,System.Management.dll',
        '/resource:Window.xaml,Window','/resource:Art/Gate.png,Gate','/resource:PublisherKey.txt,PublisherKey')
    # All users get the same executable. This new pack key only opens public builds.
    $key = & (Join-Path $PSScriptRoot 'Publisher/PublicPackKey.ps1') -CreateIfMissing
    try {
        $resource=Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString('N')+'.tmp')
        [IO.File]::WriteAllBytes($resource,$key)
        $opts+="/resource:$resource,PublicPack"
    } finally { [Array]::Clear($key,0,$key.Length) }
    if(Test-Path 'Art/Seal.ico'){$opts+='/win32icon:Art/Seal.ico'}
    if(Test-Path 'app.manifest'){$opts+='/win32manifest:app.manifest'}
    if($Check){$opts+=@('/define:CHECKS','/target:exe','/main:Bbaebius.Checks','Tests\Checks.cs')}
    else{$opts+='/target:winexe'}
    & $compiler @opts *.cs
    if($LASTEXITCODE){throw 'Launcher build failed'}
    $len=(Get-Item $exe).Length
    if($len -ge 10000000){throw 'Launcher exceeds 10 MB'}
    "$exe  $len bytes"
    (Get-FileHash $exe).Hash
} finally {
    if($resource -and [IO.File]::Exists($resource)){[IO.File]::Delete($resource)}
    Pop-Location
}
