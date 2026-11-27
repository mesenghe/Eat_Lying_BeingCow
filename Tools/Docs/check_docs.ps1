# 에이전트 문서(Agent/)의 정합성을 검사한다. 파일은 읽기만 하고 수정하지 않는다.
# 검사 항목
#  1. 진입 파일: AGENTS.md 존재, CLAUDE.md·GEMINI.md가 AGENTS.md를 가리키는지
#  2. PLANS 작업리스트: 상태 값, task 링크 존재, 완료 task의 미체크 항목, 진행중 개수, 담당 칸
#  3. PLANS 최근 작업 로그 줄 수(20줄 이상이면 LOGS 이동 필요)
#  4. Markdown 상대 링크 깨짐
#  5. ARCHITECTURE 구조 섹션의 경로 존재
#  6. PROJECT.md의 (작성) 표시 남음
#  7. PENDING_ISSUES에서 같은 파일 의심 3건 이상
#  8. HANDOFF 존재, 현재 task와 PLANS 진행중 단계 일치
# 사용: powershell -ExecutionPolicy Bypass -File Tools\Docs\check_docs.ps1 [-Root 프로젝트루트]
# 종료 코드: ERROR가 있으면 1, 없으면 0
[CmdletBinding()]
param(
    [string]$Root = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($Root)) {
    $Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
}
$Root = (Resolve-Path -LiteralPath $Root).Path
$agentDir = Join-Path $Root 'Agent'
$docsDir = Join-Path $agentDir 'docs'

$script:errors = 0
$script:warnings = 0
function Write-CheckError([string]$message) { $script:errors++; Write-Output "[ERROR] $message" }
function Write-CheckWarn([string]$message) { $script:warnings++; Write-Output "[WARN]  $message" }

# 파일을 UTF-8로 읽어 줄 배열로 돌려준다.
function Read-Lines([string]$path) {
    return @(Get-Content -LiteralPath $path -Encoding UTF8)
}

# HTML 주석(<!-- -->)을 지운 본문을 돌려준다. 양식 안내 주석 속 예시를 검사 대상에서 빼기 위함.
function Remove-HtmlComments([string]$text) {
    return [regex]::Replace($text, '(?s)<!--.*?-->', '')
}

# "## 제목" 섹션의 줄들을 다음 "## " 제목 전까지 돌려준다.
function Get-Section([string[]]$lines, [string]$heading) {
    $result = New-Object System.Collections.Generic.List[string]
    $inside = $false
    foreach ($line in $lines) {
        if ($line -match '^## ') {
            if ($inside) { break }
            if ($line.Trim() -eq "## $heading") { $inside = $true; continue }
        }
        if ($inside) { $result.Add($line) }
    }
    return $result.ToArray()
}

# 마크다운 표 한 줄을 칸 배열로 나눈다.
function Split-Row([string]$line) {
    $trimmed = $line.Trim()
    if ($trimmed.StartsWith('|')) { $trimmed = $trimmed.Substring(1) }
    if ($trimmed.EndsWith('|')) { $trimmed = $trimmed.Substring(0, $trimmed.Length - 1) }
    return @($trimmed.Split('|') | ForEach-Object { $_.Trim() })
}

if (!(Test-Path -LiteralPath $agentDir -PathType Container)) {
    Write-CheckError "Agent 폴더가 없습니다: $agentDir"
    exit 1
}

# 1. 진입 파일
if (!(Test-Path -LiteralPath (Join-Path $Root 'AGENTS.md'))) { Write-CheckError '루트 AGENTS.md가 없습니다.' }
foreach ($pointer in @('CLAUDE.md', 'GEMINI.md')) {
    $pointerPath = Join-Path $Root $pointer
    if (!(Test-Path -LiteralPath $pointerPath)) {
        Write-CheckWarn "$pointer 가 없습니다. (해당 에이전트를 쓰지 않으면 무시)"
    }
    elseif (-not ((Get-Content -LiteralPath $pointerPath -Raw -Encoding UTF8) -match 'AGENTS\.md')) {
        Write-CheckError "$pointer 가 AGENTS.md를 가리키지 않습니다."
    }
}

# 2·3. PLANS
$plansPath = Join-Path $docsDir 'PLANS.md'
if (!(Test-Path -LiteralPath $plansPath)) {
    Write-CheckError 'docs/PLANS.md가 없습니다.'
}
else {
    $plansLines = Read-Lines $plansPath
    $tableLines = @(Get-Section $plansLines '작업리스트' | Where-Object { $_.Trim().StartsWith('|') })
    if ($tableLines.Count -lt 2) {
        Write-CheckError 'PLANS 작업리스트 표를 찾지 못했습니다.'
    }
    else {
        $header = Split-Row $tableLines[0]
        $taskCol = [array]::IndexOf($header, 'Task 문서')
        $statusCol = [array]::IndexOf($header, '상태')
        $ownerCol = [array]::IndexOf($header, '담당')
        $stepCol = [array]::IndexOf($header, '단계')
        if ($ownerCol -lt 0) { Write-CheckWarn 'PLANS 작업리스트에 담당 칸이 없습니다.' }
        if ($taskCol -lt 0 -or $statusCol -lt 0) {
            Write-CheckError 'PLANS 작업리스트에 Task 문서 또는 상태 칸이 없습니다.'
        }
        else {
            $inProgress = New-Object System.Collections.Generic.List[string]
            $dataRows = @()
            if ($tableLines.Count -gt 2) { $dataRows = @($tableLines[2..($tableLines.Count - 1)]) }
            foreach ($row in $dataRows) {
                $cells = Split-Row $row
                $step = if ($stepCol -ge 0 -and $stepCol -lt $cells.Count) { $cells[$stepCol] } else { '?' }
                $status = if ($statusCol -lt $cells.Count) { $cells[$statusCol] } else { '' }
                if (@('예정', '진행중', '확인대기', '완료') -notcontains $status) {
                    Write-CheckError "PLANS $step : 상태 값 '$status' 은(는) 예정/진행중/확인대기/완료가 아닙니다."
                }
                if ($status -eq '진행중') {
                    $inProgress.Add($step)
                    if ($ownerCol -ge 0 -and ($ownerCol -ge $cells.Count -or [string]::IsNullOrWhiteSpace($cells[$ownerCol]))) {
                        Write-CheckWarn "PLANS $step : 진행중인데 담당이 비어 있습니다."
                    }
                }
                $taskCell = if ($taskCol -lt $cells.Count) { $cells[$taskCol] } else { '' }
                $linkMatch = [regex]::Match($taskCell, '\]\(([^)]+)\)')
                if (-not $linkMatch.Success) {
                    Write-CheckError "PLANS $step : Task 문서 링크가 없습니다."
                    continue
                }
                $taskPath = Join-Path $docsDir ($linkMatch.Groups[1].Value -replace '/', '\')
                if (!(Test-Path -LiteralPath $taskPath)) {
                    Write-CheckError "PLANS $step : task 문서가 없습니다: $($linkMatch.Groups[1].Value)"
                    continue
                }
                if ($status -eq '완료') {
                    $taskBody = Remove-HtmlComments (Get-Content -LiteralPath $taskPath -Raw -Encoding UTF8)
                    $unchecked = @([regex]::Matches($taskBody, '(?m)^\s*- \[ \]')).Count
                    if ($unchecked -gt 0) {
                        Write-CheckError "PLANS $step : 완료인데 task 문서에 미체크 항목이 $unchecked 개 있습니다."
                    }
                }
            }
            if ($inProgress.Count -gt 1) {
                Write-CheckWarn "진행중 task가 $($inProgress.Count)개입니다($($inProgress -join ', ')). 구현은 한 번에 하나(AGENT_COORDINATION)."
            }

            # 8. HANDOFF와 PLANS 진행중 단계 비교
            $handoffPath = Join-Path $docsDir 'HANDOFF.md'
            if (!(Test-Path -LiteralPath $handoffPath)) {
                Write-CheckError 'docs/HANDOFF.md가 없습니다.'
            }
            else {
                $handoffTaskLines = @(Get-Section (Read-Lines $handoffPath) '현재 상태' | Where-Object { $_ -match '^- 현재 task:' })
                if ($handoffTaskLines.Count -ne 1) {
                    Write-CheckError "HANDOFF의 '현재 task' 줄을 찾지 못했습니다."
                }
                else {
                    $handoffTask = ($handoffTaskLines[0] -replace '^- 현재 task:', '').Trim()
                    if ($inProgress.Count -eq 0 -and $handoffTask -ne '없음') {
                        Write-CheckWarn "HANDOFF 현재 task가 '$handoffTask' 인데 PLANS에 진행중 task가 없습니다."
                    }
                    elseif ($inProgress.Count -eq 1 -and $handoffTask -ne $inProgress[0]) {
                        Write-CheckWarn "HANDOFF 현재 task('$handoffTask')와 PLANS 진행중 단계('$($inProgress[0])')가 다릅니다."
                    }
                }
            }
        }
    }
    $logLines = @(Get-Section $plansLines '최근 작업 로그' | Where-Object { $_ -match '^- ' })
    if ($logLines.Count -ge 20) {
        Write-CheckWarn "PLANS 최근 작업 로그가 $($logLines.Count)줄입니다. 오래된 15줄을 LOGS.md로 옮겨야 합니다."
    }
}

# 4. Markdown 상대 링크
$markdownFiles = @(Get-ChildItem -LiteralPath $agentDir -Recurse -Filter '*.md' -File)
$markdownFiles += @(Get-ChildItem -LiteralPath $Root -Filter '*.md' -File)
foreach ($file in $markdownFiles) {
    $text = Remove-HtmlComments (Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8)
    if ($null -eq $text) { continue }
    $text = [regex]::Replace($text, '(?s)```.*?```', '')
    foreach ($match in [regex]::Matches($text, '\]\(([^)\s]+)\)')) {
        $target = $match.Groups[1].Value
        if ($target -match '^(https?|mailto|file):' -or $target.StartsWith('#')) { continue }
        $target = ($target -split '#')[0]
        if ([string]::IsNullOrWhiteSpace($target)) { continue }
        $resolved = Join-Path $file.DirectoryName ([uri]::UnescapeDataString($target) -replace '/', '\')
        if (!(Test-Path -LiteralPath $resolved)) {
            $relativeFile = $file.FullName.Substring($Root.Length + 1)
            Write-CheckError "깨진 링크: $relativeFile -> $target"
        }
    }
}

# 5. ARCHITECTURE 구조 섹션 경로
$architecturePath = Join-Path $docsDir 'ARCHITECTURE.md'
if (Test-Path -LiteralPath $architecturePath) {
    $structure = Remove-HtmlComments ((Get-Section (Read-Lines $architecturePath) '현재 프로젝트 폴더 책임과 구조') -join "`n")
    foreach ($match in [regex]::Matches($structure, '`([^`\s]+)`')) {
        $candidate = $match.Groups[1].Value
        if ($candidate -notmatch '/' -or $candidate -match '[\*\{\}<>]' -or $candidate.StartsWith('/')) { continue }
        # 프로젝트 루트 또는 Agent 아래의 실제 최상위 폴더로 시작하는 경로만 검사한다. (하위 항목의 상대 경로는 건너뜀)
        $firstPart = ($candidate -split '/')[0]
        $isRootPath = (Test-Path -LiteralPath (Join-Path $Root $firstPart) -PathType Container) -or (Test-Path -LiteralPath (Join-Path $agentDir $firstPart) -PathType Container)
        if (-not $isRootPath) { continue }
        $pathText = $candidate -replace '/', '\'
        $exists = (Test-Path -LiteralPath (Join-Path $Root $pathText)) -or (Test-Path -LiteralPath (Join-Path $agentDir $pathText))
        if (-not $exists) { Write-CheckWarn "ARCHITECTURE 구조 섹션의 경로가 없습니다: $candidate" }
    }
}

# 6. PROJECT.md
$projectPath = Join-Path $agentDir 'PROJECT.md'
if (!(Test-Path -LiteralPath $projectPath)) {
    Write-CheckError 'Agent/PROJECT.md가 없습니다.'
}
else {
    $projectBody = Remove-HtmlComments (Get-Content -LiteralPath $projectPath -Raw -Encoding UTF8)
    $unfilled = @([regex]::Matches($projectBody, '\(작성\)')).Count
    if ($unfilled -gt 0) { Write-CheckWarn "PROJECT.md에 채우지 않은 (작성) 항목이 $unfilled 개 있습니다." }
}

# 7. PENDING_ISSUES 같은 파일 3건 이상
$pendingPath = Join-Path $docsDir 'PENDING_ISSUES.md'
if (Test-Path -LiteralPath $pendingPath) {
    $entries = @(Get-Section (Read-Lines $pendingPath) '보류된 의심' | Where-Object { $_ -match '^- ' })
    $counts = @{}
    foreach ($entry in $entries) {
        $names = @([regex]::Matches($entry, '`([^`]+\.(h|cpp|cs|uasset|umap|py|ps1))`') | ForEach-Object { $_.Groups[1].Value } | Select-Object -Unique)
        foreach ($name in $names) {
            if ($counts.ContainsKey($name)) { $counts[$name]++ } else { $counts[$name] = 1 }
        }
    }
    foreach ($name in $counts.Keys) {
        if ($counts[$name] -ge 3) {
            Write-CheckWarn "보류 의심이 $($counts[$name])건인 파일: $name — 정리 task 제안 대상(WORKFLOW Pending Issues 관리)."
        }
    }
}

Write-Output ''
Write-Output "결과: ERROR $($script:errors)개, WARN $($script:warnings)개"
if ($script:errors -gt 0) { exit 1 }
exit 0
