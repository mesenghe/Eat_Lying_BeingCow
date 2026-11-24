# 패키지의 게임 폴더(Archive\Windows) 전체를 배포용 zip으로 만든다.
# - zip 안의 최상위 폴더 이름은 게임 폴더 이름(Windows)이다.
# - 경로 구분자를 표준인 '/'로 기록한다. (.NET Framework의 ZipFile.CreateFromDirectory는 '\'를 기록해 일부 압축 프로그램에서 폴더가 풀리지 않는다)
# - ZipArchive는 2GB를 넘는 파일을 Zip64로 기록한다.
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$GameFolder,
    [Parameter(Mandatory = $true)][string]$ZipPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

if (!(Test-Path -LiteralPath $GameFolder -PathType Container)) {
    throw "Game folder not found: $GameFolder"
}
if (Test-Path -LiteralPath $ZipPath) {
    throw "Zip already exists (not overwritten): $ZipPath"
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$root = (Resolve-Path -LiteralPath $GameFolder).Path.TrimEnd('\')
$topName = Split-Path -Leaf $root
$stream = [IO.File]::Open($ZipPath, [IO.FileMode]::CreateNew)
try {
    $archive = New-Object IO.Compression.ZipArchive($stream, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($file in Get-ChildItem -LiteralPath $root -Recurse -File) {
            $relative = $file.FullName.Substring($root.Length + 1).Replace('\', '/')
            $entryName = "$topName/$relative"
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $archive, $file.FullName, $entryName, [IO.Compression.CompressionLevel]::Optimal)
        }
    }
    finally {
        $archive.Dispose()
    }
}
finally {
    $stream.Dispose()
}

Write-Output ("Zip: {0} ({1:N2} GB)" -f $ZipPath, ((Get-Item -LiteralPath $ZipPath).Length / 1GB))
