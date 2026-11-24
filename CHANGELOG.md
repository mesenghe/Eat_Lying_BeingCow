# Changelog

## 1.0.0 — 2026-11-18

CodexYahoo(UE 5.8, 2026-08~11) 종료 회고를 바탕으로 처음 만든 템플릿입니다.
적용 조건: Unreal 전용, 1인 개발, GPT/Codex·Claude·Gemini 동시 운영(구현은 한 번에 하나).

### 추가
- 진입 파일 3종: `AGENTS.md`(원본), `CLAUDE.md`·`GEMINI.md`(포인터)
- `Agent/PROJECT.md`: 프로젝트 기본 사실의 유일한 기록처, 범위 변경 시 갱신 트리거
- `docs/AGENT_COORDINATION.md`: 담당 표시, 공유 기록 부분 수정, 빌드·에디터 독점, 에셋 외부 덮어쓰기 금지, 교차 리뷰
- `docs/NETWORK_CHECKLIST.md`: 리슨 서버 설계 원칙, 구현 순서, 결과 확인 항목(중간 접속, 호스트 화면 차이, 패키지 실행)
- `docs/RELEASE_CHECKLIST.md`: 패키징 전 정리 → 배포판 정리 → 패키징·압축 → 출시 후 정리
- `HARNESS.md`: 프로젝트 종료 회고 절차, 템플릿 반영 후보 알림
- `Design/GDD_TEMPLATE.md`, `Design/guides/`(컷신 가이드 참고 예시)
- `Tools/Docs/check_docs.ps1`: 문서 정합성 검사
- `Tools/package_windows.ps1`: `.uproject` 자동 탐색, `-ProjectFile`, 프로젝트 이름 기반 zip 이름

### 변경
- `WORKFLOW.md`: 승인 양식에 `담당 에이전트`·`수정 대상 에셋`·`네트워크 영향` 추가, 6번 의심 항목에 1,500줄 조건 추가, 같은 파일 보류 의심 3건 시 정리 task 제안, 로그 형식 `- YYYY-MM-DD [에이전트]: 내용`
- `TESTING.md`: task별 확인 모드(`수동 실행 확인`/`에이전트 참고 확인 허용`), `(참고)` 기록 규칙, Unreal 빌드 규칙(헤더 변경 시 정식 빌드), 네트워크 기능 확인
- `STYLEGUIDE.md`: 클래스 경로·이름 문자열 분기 금지, 헤더 책임 주석, 에디터 Python 스크립트 규칙, 프로젝트 C++ 접두어
- `TASK_WRITING.md`·`_template.md`·`MAKE_REQUEST_TEMPLATE.md`: task 머리 정보(담당·확인 모드·네트워크 영향), 요청 판단 기준을 "진행중 task와 수정 대상 겹침"으로 교체, 예시 일반화
- `ARCHITECTURE.md`: 구조 섹션에 task 목록·C++ 파일별 설명 나열 금지
- `PLANS.md`: `담당` 열 추가
- `RULE_ORIGINS.md`: 위 변경의 출처 등재, 출처 미기록 규칙 `기억 안 남` 등재, 조건부 보류 "문서 lint" 발동 처리
- `AUDIT_LOG.md`: 2026-11-18 감사 이력, 미결 항목 갱신

### 제외
- 3인 역할 분담 문서(역할별 지시문, 역할 진행 기록 4종, 통합 계약, 리슨 서버 팀 통합 기준) — 네트워크 교훈은 `NETWORK_CHECKLIST.md`로 이관
- 캐릭터 전용 task 폴더와 요청 양식, CodexYahoo 전용 에디터 Python 스크립트
