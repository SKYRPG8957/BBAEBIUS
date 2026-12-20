#requires -Version 7.4
# Encrypt reviewed Windows ZIPs locally. Only the *.bbpack file is a release asset.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Zip,[Parameter(Mandatory)][string]$Sha256,
      [Parameter(Mandatory)][string]$Output,[switch]$Initialize)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if(!$IsWindows){throw 'Run on the Windows publisher PC'}
$source=Get-Item -LiteralPath $Zip
if($source.Name -notmatch '^BBAEBIUS-MP[0-9]+-Win64\.zip$' -or
   $Sha256 -notmatch '^[0-9A-Fa-f]{64}$' -or
   (Get-FileHash -LiteralPath $source.FullName).Hash -ne $Sha256){throw 'Check the approved release ZIP and SHA-256'}
$target=[IO.Path]::GetFullPath($Output,(Get-Location).Path)
if([IO.Path]::GetExtension($target) -ne '.bbpack' -or (Test-Path -LiteralPath $target)){throw 'Choose a new .bbpack output'}
$store=Join-Path $env:LOCALAPPDATA 'BBAEBIUS-Publisher'
$secret=Join-Path $store 'windows-team-v1.dpapi'
$entropy=[Text.Encoding]::ASCII.GetBytes('BBAEBIUS team distribution v1')
if($Initialize) {
    [void][IO.Directory]::CreateDirectory($store)
    $key=[Security.Cryptography.RandomNumberGenerator]::GetBytes(32)
    $protected=[Security.Cryptography.ProtectedData]::Protect($key,$entropy,[Security.Cryptography.DataProtectionScope]::CurrentUser)
    $outKey=[IO.File]::Open($secret,[IO.FileMode]::CreateNew)
    try{$outKey.Write($protected,0,$protected.Length)} finally {$outKey.Dispose();[Array]::Clear($key,0,$key.Length)}
}
$key=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($secret),$entropy,[Security.Cryptography.DataProtectionScope]::CurrentUser)
try {
    $aes=[Security.Cryptography.AesGcm]::new($key,16)
    $inputZip=$source.OpenRead()
    $outPack=[IO.File]::Open($target,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
    $block=1048576
    $tag=[byte[]]::new(16)
    $plain=[byte[]]::new($block)
    $cipher=[byte[]]::new($block)
    $verified=[byte[]]::new($block)
    $audit=[Security.Cryptography.IncrementalHash]::CreateHash([Security.Cryptography.HashAlgorithmName]::SHA256)
    $sha=$Sha256.ToLowerInvariant()
    while($inputZip.Position -lt $inputZip.Length){
        $pos=$inputZip.Position
        $n=[int][Math]::Min([long]$block,$inputZip.Length-$pos)
        if($n -ne $block){ $plain=[byte[]]::new($n);$cipher=[byte[]]::new($n);$verified=[byte[]]::new($n) }
        $inputZip.ReadExactly($plain,0,$n)
        $nonce=[Security.Cryptography.RandomNumberGenerator]::GetBytes(12)
        $aad=[Text.Encoding]::ASCII.GetBytes("BBAEBIUS-AESGCM-1|$sha|$pos|$n")
        $aes.Encrypt($nonce,$plain,$cipher,$tag,$aad)
        $aes.Decrypt($nonce,$cipher,$tag,$verified,$aad)
        $audit.AppendData($verified)
        $outPack.Write($nonce,0,12)
        $outPack.Write($tag,0,16)
        $outPack.Write($cipher,0,$n)
    }
    if([Convert]::ToHexString($audit.GetHashAndReset()) -ne $sha){throw 'Authentication failed'}
    $expected=$inputZip.Length+28*[Math]::Ceiling($inputZip.Length/$block)
    if($outPack.Length -ne $expected){throw 'Pack length mismatch'}
    $outPack.Flush($true)
}finally{
    [Array]::Clear($key,0,$key.Length)
    $outPack.Dispose(); $inputZip.Dispose(); $aes.Dispose();$audit.Dispose()
}
(Get-FileHash -LiteralPath $target).Hash
