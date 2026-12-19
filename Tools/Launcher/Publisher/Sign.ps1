# Windows user key. Only the public part is embedded in the player.
[CmdletBinding(DefaultParameterSetName='Sign')]
param(
    [Parameter(Mandatory,ParameterSetName='Setup')][switch]$CreatePublisher,
    [Parameter(Mandatory,ParameterSetName='Sign')][string]$Unsigned,
    [Parameter(Mandatory,ParameterSetName='Sign')][string]$Output
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$name='BBAEBIUS.Windows.Update.1'
$provider=[Security.Cryptography.CngProvider]::MicrosoftSoftwareKeyStorageProvider
$publicFile=Join-Path $PSScriptRoot '../PublisherKey.txt'
$exists=[Security.Cryptography.CngKey]::Exists($name,$provider)
if($CreatePublisher){
    if(Test-Path -LiteralPath $publicFile){throw 'This checkout already has a publisher. Do not replace its key.'}
    if(!$exists){
        $cfg=New-Object Security.Cryptography.CngKeyCreationParameters
        $cfg.Provider=$provider
        $cfg.ExportPolicy=[Security.Cryptography.CngExportPolicies]::None
        $cfg.KeyUsage=[Security.Cryptography.CngKeyUsages]::Signing
        $len=New-Object Security.Cryptography.CngProperty('Length',[BitConverter]::GetBytes([int]3072),[Security.Cryptography.CngPropertyOptions]::None)
        $cfg.Parameters.Add($len)
        $k=[Security.Cryptography.CngKey]::Create([Security.Cryptography.CngAlgorithm]::Rsa,$name,$cfg)
        $k.Dispose()
    }
} elseif(!$exists){throw 'The original Windows publisher account is required.'}
$key=[Security.Cryptography.CngKey]::Open($name,$provider)
try {
    $pub=[Convert]::ToBase64String($key.Export([Security.Cryptography.CngKeyBlobFormat]::GenericPublicBlob))
    if($CreatePublisher){
        [IO.File]::WriteAllText($publicFile,$pub+[char]10,[Text.Encoding]::ASCII)
        Write-Output 'Created the public verification key. The private key stays in the Windows key store.'
        return
    }
    if([IO.File]::ReadAllText($publicFile).Trim() -cne $pub){throw 'Publisher does not match this launcher.'}
    $bytes=[IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Unsigned).Path)
    if($bytes.Length -gt 131000 -or $bytes.Length -lt 100 -or $bytes[-1] -ne 10 -or
       ![Text.Encoding]::UTF8.GetString($bytes).StartsWith("BBAEBIUS-WIN64/1"+[char]10)){throw 'Expected a launcher index.'}
    $rsa=[Security.Cryptography.RSACng]::new($key)
    try {
        $signature=$rsa.SignData($bytes,[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)
        $head=[Text.Encoding]::ASCII.GetBytes([Convert]::ToBase64String($signature)+[char]10)
        $fs=[IO.File]::Open($Output,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
        try {
            $fs.Write($head,0,$head.Length)
            $fs.Write($bytes,0,$bytes.Length)
        } finally { $fs.Dispose() }
        Get-FileHash -Algorithm SHA256 -LiteralPath $Output
    } finally { $rsa.Dispose() }
} finally { $key.Dispose() }
