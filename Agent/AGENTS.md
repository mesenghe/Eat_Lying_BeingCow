# AGENTS.md

이 문서는 이 저장소에서 작업하는 AI 에이전트의 시작 문서입니다.

## 프로젝트 개요

- 프로젝트 이름, 엔진 버전, 경로, 범위 같은 기본 사실은 `PROJECT.md`에만 기록합니다. 이 문서에는 다시 적지 않습니다.
- 개발 형태: Unreal Engine(C++, Blueprint) 1인 개발, 여러 AI 에이전트(GPT/Codex, Claude, Gemini)를 역할 구분 없이 교대 운영
- 방식: 사용자가 task를 요청하고, 에이전트는 task 문서와 승인 절차를 기준으로 단계별로 구현합니다.

## 문서 맵

- `AGENTS.md`: AI 에이전트용 시작 문서, 문서 맵과 트리거
- `PROJECT.md`: 프로젝트 기본 사실(이름, 경로, 엔진 버전, 멀티플레이 여부, 범위)의 유일한 기록처
- `docs/HARNESS.md`: 하네스 엔지니어링 개념 안내, 이탈 대응, 규칙 추가와 출처 기록 기준, 프로젝트 종료 회고
- `docs/WORKFLOW.md`: task 진행 순서, 구현 전 승인 절차, 상태 관리 규칙
- `docs/AGENT_COORDINATION.md`: 여러 에이전트 교대 운영 시 담당 표시, 모델 교체 인계, 공유 기록 수정, 빌드·에디터 독점 규칙
- `docs/PLANS.md`: 단계별 진행 현황과 최근 작업 로그
- `docs/HANDOFF.md`: 모델이 바뀌어도 이어서 작업하기 위한 현재 상태 한 장
- `docs/ARCHITECTURE.md`: 프로젝트 구조, 폴더 책임, 파일 배치 원칙
- `docs/STYLEGUIDE.md`: Unreal C++/Blueprint/에셋/에디터 스크립트 작업 규칙과 이름 규칙
- `docs/TESTING.md`: 검증 기준, 확인 모드, Unreal 빌드 확인 규칙
- `docs/NETWORK_CHECKLIST.md`: 멀티플레이 기능의 설계 원칙, 구현 순서, 네트워크 결과 확인 항목 (`PROJECT.md`의 멀티플레이가 `없음`이면 사용하지 않음)
- `docs/RELEASE_CHECKLIST.md`: 패키징 전 정리, 배포판 정리, 패키징·배포 압축·출시 후 정리 절차
- `docs/TASK_WRITING.md`: task 문서 작성과 구현 후 갱신 규칙
- `docs/LOGS.md`: `docs/PLANS.md`에서 이동한 이전 작업 로그 보관 (WORKFLOW 절차 내부용, 별도 트리거 없음)
- `docs/PENDING_ISSUES.md`: 해소되지 않은 구조 의심과 보류 이슈 기록 (WORKFLOW 절차 내부용, 별도 트리거 없음)
- `docs/RULE_ORIGINS.md`: 규칙별 출처(원인 실패·설계 의도) 장부 (규칙 추가·수정·재검증 시에만 참조, 평소에는 읽지 않음)
- `docs/AUDIT_LOG.md`: 하네스 감사 체크리스트와 감사 이력 (사용자가 감사를 요청할 때만 참조, 평소에는 읽지 않음)
- `Design/GDD.md`: 게임 디자인 문서 (새 프로젝트에서 `Design/GDD_TEMPLATE.md`를 복사해 작성)
- `Design/guides/`: 에디터 작업 참고 가이드 (사용자가 에디터 작업 방법을 물을 때 참고)
- `Tasks/_template.md`: 새 task 문서 작성용 최소 복사 템플릿
- `Tasks/MAKE_REQUEST_TEMPLATE.md`: 사용자가 새 task를 요청할 때 쓰는 양식 (에이전트는 이 양식으로 된 요청을 받는 쪽)
- `../Tools/Docs/check_docs.ps1`: 문서 정합성 검사 스크립트 (PLANS 상태와 task 체크박스, 링크, 로그 길이, 진입 파일 확인)

## 먼저 읽을 문서

세션 첫 작업 시작 전 아래 문서를 순서대로 읽습니다.

1. `docs/HARNESS.md`
2. `docs/WORKFLOW.md`
3. `docs/PLANS.md`
4. `docs/HANDOFF.md`
5. `docs/AGENT_COORDINATION.md`

세션 시작 시에는 위 다섯 문서만 읽으며, 이 문서들에서 참조하는 다른 문서는 아래 트리거가 발생하거나 현재 task의 작업 흐름을 실제로 진행할 때만 확인합니다.

같은 세션에서 이미 읽은 문서는 다시 읽지 않습니다. 재확인이 필요하면 관련 구간만 조회합니다. 다만 task 전환, 문서 충돌, 상태 불일치처럼 흐름 판단에 영향이 있는 경우에는 관련 문서를 다시 넓게 확인할 수 있습니다. 공유 기록 문서를 수정하기 직전의 재확인은 `docs/AGENT_COORDINATION.md`를 따릅니다.

이후 같은 세션에서는 아래 상황에서 관련 문서를 기준으로 판단합니다.

- task 시작, 전환, 상태 갱신 전 → `docs/PLANS.md`, `docs/WORKFLOW.md`, `docs/AGENT_COORDINATION.md`
- 다른 모델의 작업을 이어받을 때, 파일 묶음 수정·빌드·에디터 실행·사용자 확인 요청 직전 → `docs/HANDOFF.md` (`docs/AGENT_COORDINATION.md`의 `모델 교체 인계`)
- 프로젝트 이름·경로·엔진 버전·범위를 판단하거나, 범위가 바뀌는 task를 시작하기 전 → `PROJECT.md`
- 구조 변경, 새 폴더/맵/에셋 타입 추가, 새 파일·자산의 배치 결정 전 → `docs/ARCHITECTURE.md`
- 코드 수정, 새 시스템 구현, 새 파일·자산의 이름 결정, 에디터 Python 스크립트 작성 전 → `docs/STYLEGUIDE.md`
- 검증 단계 전, 빌드·에디터 실행 전 → `docs/TESTING.md`
- 승인 요청의 `네트워크 영향`이 `있음`인 task의 구현과 결과 확인 작성 전 → `docs/NETWORK_CHECKLIST.md`
- 패키징, 배포, 출시 후 정리 task 시작 전 → `docs/RELEASE_CHECKLIST.md`
- task 문서 작성 또는 갱신 전 → `docs/TASK_WRITING.md`, `Tasks/_template.md`
- 사용자가 하네스 감사 또는 프로젝트 종료 회고를 요청할 때 → `docs/AUDIT_LOG.md`
- 하네스 규칙 추가, 문서 절차 조정, 에이전트 흐름 이탈 대응, `.md` 문서 규칙 위반 발견 시 → 답변이나 수정 제안 전에 반드시 `docs/HARNESS.md`를 다시 확인한다.

## 문서 처리 규칙

- Markdown 문서는 UTF-8로 저장합니다.
- PowerShell에서 Markdown을 읽을 때는 `Get-Content -Encoding UTF8`을 사용합니다.
