[CmdletBinding()]
param([switch]$Check,[switch]$Team)
$ErrorActionPreference='Stop'
$fw="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$compiler=Join-Path $fw 'csc.exe'
if(!(Test-Path $compiler)){throw '.NET Framework 4.8 x64 is required'}
$out=Join-Path $PSScriptRoot '../../Saved/Delivery/Launcher-1.1'
if($Team){$out=Join-Path $PSScriptRoot '../../Saved/Delivery/Team-1.1'}
if($Check){$out=Join-Path $PSScriptRoot '../../Saved/Perf/Launcher'}
New-Item -Type Directory -Force -Path $out |Out-Null
$resource=$null
Push-Location $PSScriptRoot
try {
    if((Get-Item 'Art/Gate.png').Length -lt 50000){throw 'Pull the Git LFS image before building.'}
    $exe=Join-Path $out 'BBAEBIUS-Launcher.exe'
    $opts=@('/nologo','/platform:x64','/optimize+','/codepage:65001','/warn:4','/warnaserror+',
        "/out:$exe","/lib:$fw\WPF",'/r:PresentationCore.dll,PresentationFramework.dll,WindowsBase.dll,System.Xaml.dll',
        '/r:System.IO.Compression.dll,System.Windows.Forms.dll,System.Drawing.dll',
        '/resource:Window.xaml,Window','/resource:Art/Gate.png,Gate','/resource:PublisherKey.txt,PublisherKey')
    if($Team){
        $sealed=Join-Path $env:LOCALAPPDATA 'BBAEBIUS-Publisher/windows-team-v1.dpapi'
        $key=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($sealed),[Text.Encoding]::ASCII.GetBytes('BBAEBIUS team distribution v1'),[Security.Cryptography.DataProtectionScope]::CurrentUser)
        try {
            if($key.Length -ne 32){throw 'Unexpected team package key'}
            $resource=Join-Path (Split-Path -Parent $sealed) ([Guid]::NewGuid().ToString('N')+'.tmp')
            [IO.File]::WriteAllBytes($resource,$key)
        } finally { [Array]::Clear($key,0,$key.Length) }
        $exe=Join-Path $out 'BBAEBIUS-Team.exe'
        $opts[6]="/out:$exe"
        $opts+="/resource:$resource,TeamPass"
    }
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
