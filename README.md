# Unreal Agent Template

Unreal Engine 1인 개발 프로젝트에서 여러 AI 에이전트(GPT/Codex, Claude, Gemini)를 함께 운영하기 위한 에이전트 문서(하네스) 템플릿입니다.
CodexYahoo 프로젝트(UE 5.8, 2026-08~11)의 운영 문서를 회고해 만들었습니다.

## 구성

```
AgentTemplate/
├─ README.md          이 문서 (템플릿 사용·관리 방법)
├─ BOOTSTRAP.md       새 프로젝트에 적용하는 순서
├─ CHANGELOG.md       템플릿 버전별 변경 기록
├─ TEMPLATE_VERSION   현재 템플릿 버전
└─ template/          ← 이 폴더의 내용을 새 UE 프로젝트 루트에 그대로 복사
   ├─ AGENTS.md       모든 에이전트의 진입점 (규칙 원본)
   ├─ CLAUDE.md       AGENTS.md를 가리키는 포인터 (Claude)
   ├─ GEMINI.md       AGENTS.md를 가리키는 포인터 (Gemini)
   ├─ Agent/
   │  ├─ AGENTS.md    문서 맵과 읽기 트리거
   │  ├─ PROJECT.md   프로젝트 기본 사실 (새 프로젝트마다 작성)
   │  ├─ docs/        규칙 문서 + 기록 문서(빈 양식)
   │  ├─ Tasks/       task 양식, 요청 양식
   │  └─ Design/      GDD 양식, 에디터 작업 참고 가이드
   └─ Tools/          패키징·배포 압축·문서 검사 스크립트
```

## 문서 종류

| 종류 | 문서 | 새 프로젝트에서 |
| --- | --- | --- |
| 규칙 | HARNESS, WORKFLOW, AGENT_COORDINATION, TESTING, STYLEGUIDE, TASK_WRITING, NETWORK_CHECKLIST, RELEASE_CHECKLIST | 그대로 사용 |
| 장부 | RULE_ORIGINS, AUDIT_LOG | 그대로 가져감 (규칙의 출처 이력이므로 비우지 않음) |
| 양식 | PROJECT, ARCHITECTURE 구조 섹션, Design/GDD_TEMPLATE | 채워서 사용 |
| 기록 | PLANS, LOGS, PENDING_ISSUES | 빈 상태로 시작 |

## 템플릿 관리 원칙

- 프로젝트 진행 중 바뀐 규칙은 그 프로젝트의 `Agent/`에 먼저 반영합니다. 다음 프로젝트에도 필요한 변경만 프로젝트 종료 회고(`docs/HARNESS.md`) 때 이 템플릿으로 옮깁니다.
- 템플릿을 고치면 `CHANGELOG.md`에 기록하고 `TEMPLATE_VERSION`을 올립니다.
  - 주 버전(2.0.0): 작업 흐름·승인 양식처럼 절차가 바뀜
  - 부 버전(1.1.0): 규칙·문서 추가
  - 수 버전(1.0.1): 문구·오타·예시 수정
- 규칙을 추가·변경할 때는 `template/Agent/docs/RULE_ORIGINS.md`에 출처를 함께 남깁니다.
- 이 폴더는 형상관리(git)를 사용하지 않습니다. 큰 변경 전에는 폴더를 날짜 이름으로 복사해 두는 것을 권장합니다.
