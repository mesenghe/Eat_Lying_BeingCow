# 게임 문구를 수집하고 한국어 번역을 채워 Game.locres까지 만든다. 에디터를 닫은 상태에서 실행한다.
# 순서: 수집(Gather) → 내보내기(Export, Game.po) → 번역 채우기(apply_korean_po.py) → 가져오기(Import) → 컴파일(Compile)
# 사용: powershell -ExecutionPolicy Bypass -File Tools\Localization\run_localization.ps1
[CmdletBinding()]
param(
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$project = Join-Path $root 'Eat_Lying_BeingCow.uproject'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'

if (Get-Process UnrealEditor* -ErrorAction SilentlyContinue) {
    throw '에디터가 켜져 있습니다. 저장하고 닫은 뒤 다시 실행하세요.'
}

function Invoke-GatherStep([string]$configName) {
    $config = Join-Path $root "Config\Localization\$configName"
    Write-Output "== $configName"
    & $editor $project -run=GatherText "-config=$config" -unattended -nosplash -nullrhi -nosound | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "$configName 단계가 실패했습니다(종료 코드 $LASTEXITCODE). Saved\Logs의 로그를 확인하세요." }
}

Invoke-GatherStep 'Game_Gather.ini'
Invoke-GatherStep 'Game_Export.ini'

Write-Output '== apply_korean_po.py'
$env:PYTHONIOENCODING = 'utf-8'
python -I (Join-Path $PSScriptRoot 'apply_korean_po.py') --apply
if ($LASTEXITCODE -ne 0) { throw '번역 채우기에서 빠진 항목이 있습니다. 위 경고를 확인하세요.' }

Invoke-GatherStep 'Game_Import.ini'
Invoke-GatherStep 'Game_Compile.ini'
Write-Output '완료: Content\Localization\Game\ko\Game.locres'
