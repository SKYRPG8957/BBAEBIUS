# Run on the same Windows x64 machine as the Unreal build, before UBT/UAT.
[CmdletBinding()]
param([switch]$RefreshNotices)
$ErrorActionPreference = 'Stop'
function Invoke-RoomGo {
    & go @args
    if ($LASTEXITCODE -ne 0) { throw "go $($args[0]) failed ($LASTEXITCODE)" }
}
$previous = $env:CGO_ENABLED
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:CGO_ENABLED = '0'
    if ((Invoke-RoomGo env GOOS) -ne 'windows' -or (Invoke-RoomGo env GOARCH) -ne 'amd64') {
        throw 'RoomLink is staged for Win64.'
    }
    Invoke-RoomGo mod verify
    Invoke-RoomGo test -mod=readonly -count=1 -timeout=120s ./...
    $notices = 'THIRD-PARTY-NOTICES.txt'
    $packages = Invoke-RoomGo list -mod=readonly -deps -f '{{with .Module}}{{if not .Main}}{{.Path}} {{.Version}}|{{.Dir}}{{end}}{{end}}' .
    $goRoot = Invoke-RoomGo env GOROOT
    $credits = @("Go runtime $(Invoke-RoomGo env GOVERSION)|$goRoot")
    $credits += Invoke-RoomGo list -mod=readonly -deps -f '{{.ImportPath}}' . |
        Where-Object { $_ -like 'vendor/golang.org/x/*' } |
        ForEach-Object { ($_.Split('/')[0..3]) -join '/' } | Sort-Object -Unique |
        ForEach-Object { "Go $_|$goRoot/src/$_" }
    $credits += $packages | Where-Object { $_ } | Sort-Object -Unique
    $text = "RoomLink - third-party notices and licenses" + [char]10
    foreach ($entry in $credits) {
        $label, $folder = $entry.Split('|',2)
        $license = [IO.File]::ReadAllText((Join-Path $folder 'LICENSE')).TrimEnd()
        $text += [char]10 + ('=' * 72) + [char]10 + $label + [char]10 + [char]10 + $license + [char]10
    }
    $text = $text.Replace([string][char]13, '')
    $path = Join-Path $PSScriptRoot $notices
    if ($RefreshNotices) {
        [IO.File]::WriteAllText($path,$text,[Text.UTF8Encoding]::new($false))
    } elseif (!(Test-Path -LiteralPath $path) -or
              [IO.File]::ReadAllText($path).Replace([string][char]13,'') -cne $text) {
        throw "Review changed modules, then run Build.ps1 -RefreshNotices and inspect $notices."
    }
    $out = Join-Path $PSScriptRoot '../../Binaries/Win64'
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    Invoke-RoomGo build -mod=readonly -trimpath -buildvcs=false -ldflags '-s -w' -o (Join-Path $out 'RoomLink.exe') .
    Get-FileHash -LiteralPath (Join-Path $out 'RoomLink.exe') -Algorithm SHA256
} finally {
    Pop-Location
    $env:CGO_ENABLED = $previous
}
