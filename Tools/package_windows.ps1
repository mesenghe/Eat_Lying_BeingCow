# Windows Development/Shipping 패키지를 만들고 빌드 시간과 결과 파일 크기를 기록한다.
# - 프로젝트 루트(이 스크립트의 상위 폴더)에 있는 .uproject 하나를 자동으로 찾는다. 여러 개면 -ProjectFile로 지정한다.
# - 쿡할 맵은 Config\DefaultGame.ini의 +MapsToCook 목록을 그대로 사용한다.
# - 실행마다 Saved\Packages\{구성}_{시각}_{ID} 폴더를 새로 만들어 이전 패키지를 덮어쓰지 않는다.
[CmdletBinding()]
param(
    [ValidateSet('Development', 'Shipping')]
    [string]$Configuration = 'Development',
    # 엔진 설치 경로. 기본값이 다르면 PROJECT.md의 엔진 설치 경로를 넘긴다.
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    # 비우면 프로젝트 루트의 .uproject를 자동으로 찾는다.
    [string]$ProjectFile = '',
    [switch]$DryRun,
    # 패키징 후 배포용 zip(Archive\Windows 폴더 전체 + 안내문)을 만든다.
    [switch]$Zip
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot

if ([string]::IsNullOrWhiteSpace($ProjectFile)) {
    $found = @(Get-ChildItem -LiteralPath $projectRoot -Filter '*.uproject' -File)
    if ($found.Count -ne 1) {
        throw "Expected exactly one .uproject in $projectRoot (found $($found.Count)). Use -ProjectFile."
    }
    $ProjectFile = $found[0].FullName
}
if (!(Test-Path -LiteralPath $ProjectFile -PathType Leaf)) {
    throw "Project not found: $ProjectFile"
}
$projectName = [IO.Path]::GetFileNameWithoutExtension($ProjectFile)

$uatPath = Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (!(Test-Path -LiteralPath $uatPath -PathType Leaf)) {
    throw "RunUAT.bat not found: $uatPath (use -EngineRoot)"
}

# 프로젝트 설정의 배포 맵 목록을 재사용해 스크립트와 설정이 달라지지 않게 한다.
$cookMaps = @(Get-Content -LiteralPath (Join-Path $projectRoot 'Config\DefaultGame.ini') -Encoding UTF8 |
    ForEach-Object {
        if ($_ -match '^\+MapsToCook=\(FilePath="([^"]+)"\)') { $Matches[1] }
    })
if ($cookMaps.Count -eq 0) { throw 'No MapsToCook entries found in Config\DefaultGame.ini.' }

# 실행 때마다 별도 폴더를 사용해 이전 패키지와 섞이거나 덮어쓰이지 않게 한다.
$runName = '{0}_{1}_{2}' -f $Configuration, (Get-Date -Format 'yyyyMMdd_HHmmss'), ([guid]::NewGuid().ToString('N').Substring(0, 8))
$runRoot = Join-Path $projectRoot "Saved\Packages\$runName"
$archivePath = Join-Path $runRoot 'Archive'
$stagePath = Join-Path $runRoot 'Stage'
$uatArguments = @(
    'BuildCookRun', "-project=$ProjectFile", '-noP4', '-platform=Win64',
    "-clientconfig=$Configuration", "-map=$($cookMaps -join '+')",
    '-build', '-cook', '-stage', '-package', '-SkipCookingEditorContent',
    '-pak', '-iostore', '-compressed', '-prereqs', '-nodebuginfo',
    '-archive', "-archivedirectory=$archivePath", "-stagingdirectory=$stagePath",
    '-unattended', '-utf8output'
)

if ($DryRun) {
    Write-Output "Project: $ProjectFile"
    Write-Output "RunUAT: $uatPath"
    $uatArguments | ForEach-Object { Write-Output $_ }
    Write-Output 'Dry run only: no build, cook, stage or package was executed.'
    return
}

if (Get-Process -Name UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue) {
    throw 'Close Unreal Editor and other editor commandlets before packaging.'
}
[void](New-Item -ItemType Directory -Path $runRoot)
$timer = [Diagnostics.Stopwatch]::StartNew()
$uatExitCode = -1
Push-Location -LiteralPath $projectRoot
try {
    # 인수를 배열로 전달해 경로를 셸 코드로 다시 해석하지 않는다.
    & $uatPath @uatArguments
    $uatExitCode = $LASTEXITCODE
}
finally {
    $timer.Stop()
    Pop-Location
    $archiveFiles = @()
    if (Test-Path -LiteralPath $archivePath) {
        $archiveFiles = @(Get-ChildItem -LiteralPath $archivePath -Recurse -File)
    }
    $archiveBytes = [long]0
    foreach ($archiveFile in $archiveFiles) { $archiveBytes += $archiveFile.Length }
    $report = [ordered]@{
        project = $projectName
        configuration = $Configuration
        uat_exit_code = $uatExitCode
        packaging_succeeded = ($uatExitCode -eq 0 -and $archiveFiles.Count -gt 0)
        gameplay_verified = $false
        build_cook_stage_archive_seconds = [Math]::Round($timer.Elapsed.TotalSeconds, 3)
        archive_path = $archivePath
        archive_file_count = $archiveFiles.Count
        archive_bytes = $archiveBytes
        note = 'Archive bytes exclude Stage duplication; elapsed time is not startup or loading time.'
    }
    $report | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $runRoot 'package_summary.json') -Encoding UTF8
}
if ($uatExitCode -ne 0) {
    throw "BuildCookRun failed with exit code $uatExitCode. See AutomationTool logs and $runRoot."
}
if ($archiveFiles.Count -eq 0) {
    throw "BuildCookRun returned success but the archive is empty: $archivePath"
}
Write-Output "Package: $archivePath"
Write-Output "Summary: $(Join-Path $runRoot 'package_summary.json')"

# 실행·멀티플레이 안내문을 게임 실행 파일 옆에 넣는다.
$gameFolder = Join-Path $archivePath 'Windows'
$readmeSource = Join-Path $PSScriptRoot 'Release\README_KR.txt'
if ((Test-Path -LiteralPath $gameFolder) -and (Test-Path -LiteralPath $readmeSource)) {
    Copy-Item -LiteralPath $readmeSource -Destination (Join-Path $gameFolder 'README_KR.txt') -Force
    Write-Output "Readme: $(Join-Path $gameFolder 'README_KR.txt')"
}

if ($Zip) {
    if (!(Test-Path -LiteralPath $gameFolder)) {
        throw "Game folder not found for zip: $gameFolder"
    }
    # 압축 파일 안의 최상위 폴더는 Windows다. (표준 '/' 경로, 2GB 초과 파일은 Zip64)
    $zipPath = Join-Path $runRoot ("{0}_{1}_{2}.zip" -f $projectName, $Configuration, (Get-Date -Format 'yyyyMMdd'))
    & (Join-Path $PSScriptRoot 'Release\make_release_zip.ps1') -GameFolder $gameFolder -ZipPath $zipPath
}
