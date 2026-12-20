# Publisher-side local storage. Every public launcher contains this resource.
# It is not a credential. Authenticity comes from the signed release manifest.
[CmdletBinding()]
param([switch]$CreateIfMissing)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Security
$store=Join-Path $env:LOCALAPPDATA 'BBAEBIUS-Publisher'
$secret=Join-Path $store 'windows-public-v1.dpapi'
$entropy=[Text.Encoding]::ASCII.GetBytes('BBAEBIUS public distribution v1')
if($CreateIfMissing -and !(Test-Path -LiteralPath $secret)) {
    [void][IO.Directory]::CreateDirectory($store)
    $key=New-Object byte[] 32
    $rng=[Security.Cryptography.RandomNumberGenerator]::Create()
    try { $rng.GetBytes($key) } finally { $rng.Dispose() }
    $protected=[Security.Cryptography.ProtectedData]::Protect($key,$entropy,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    $outKey=[IO.File]::Open($secret,[IO.FileMode]::CreateNew)
    try{$outKey.Write($protected,0,$protected.Length)} finally {$outKey.Dispose();[Array]::Clear($key,0,$key.Length)}
}
$key=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($secret),$entropy,[Security.Cryptography.DataProtectionScope]::CurrentUser)
if($key.Length -ne 32){throw 'Unexpected public package key length'}
return ,$key
