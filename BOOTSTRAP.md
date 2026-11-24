# Bootstrap — 새 프로젝트에 템플릿 적용하기

## 1. 복사

1. Unreal Editor에서 새 프로젝트를 만듭니다. (`.uproject`가 있는 폴더 = 프로젝트 루트)
2. 프로젝트 루트에 이미 `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `Agent/`, `Tools/`가 있는지 확인합니다. 있으면 덮어쓰기 전에 내용을 확인합니다.
3. `template/` 폴더 **안의 내용**을 프로젝트 루트에 복사합니다.

   ```powershell
   robocopy "D:\UE_Project\AgentTemplate\template" "D:\UE_Project\새프로젝트" /E /XC /XN /XO
   ```
   (`/XC /XN /XO`: 이미 있는 파일은 덮어쓰지 않음)

## 2. 프로젝트 정보 채우기

4. `Agent/PROJECT.md`의 `(작성)` 항목을 모두 채웁니다. `적용한 에이전트 템플릿 버전`에는 `TEMPLATE_VERSION` 값을 적습니다.
   - 에이전트에게 맡겨도 됩니다. 예: "PROJECT.md를 채워줘. 게임은 ○○, 엔진은 5.8, 멀티플레이는 리슨 서버, Claude는 구현, GPT는 기획, Gemini는 리뷰."
5. `Agent/Design/GDD_TEMPLATE.md`를 `Agent/Design/GDD.md`로 복사해 기획을 적습니다. 다 채우지 않아도 되며, 모르는 항목은 비워 둡니다.
6. 엔진 설치 경로가 `C:\Program Files\Epic Games\UE_5.8`이 아니면 패키징 때 `Tools/package_windows.ps1 -EngineRoot "경로"`로 넘깁니다.

## 3. 확인

7. 문서 검사를 실행합니다. `(작성)` 경고가 없고 ERROR가 0개여야 합니다.

   ```powershell
   powershell -ExecutionPolicy Bypass -File Tools\Docs\check_docs.ps1
   ```
8. 에이전트마다 새 세션을 열고 "이 저장소의 규칙 원본 문서와 세션 시작 시 읽을 문서를 알려줘"라고 물어, 세 에이전트 모두 `AGENTS.md` → `Agent/AGENTS.md` → HARNESS·WORKFLOW·PLANS·AGENT_COORDINATION을 답하는지 확인합니다.
   - Gemini가 `AGENTS.md`를 읽지 못하면 Gemini CLI 설정(`.gemini/settings.json`)의 컨텍스트 파일 이름에 `AGENTS.md`를 추가합니다.

## 4. 첫 task

9. `Agent/Tasks/MAKE_REQUEST_TEMPLATE.md`에 첫 요청을 적고, 기획 담당 에이전트에게 "이 요청으로 task를 만들어줘"라고 요청합니다.
10. 만들어진 task를 구현 담당 에이전트에게 "○○-○ task 진행해"로 맡깁니다. 이후 흐름은 `Agent/docs/WORKFLOW.md`를 따릅니다.

## 5. 프로젝트를 마칠 때

11. 출시 후 정리(`Agent/docs/RELEASE_CHECKLIST.md` 4단계)를 마치면, 에이전트에게 "프로젝트 종료 회고 진행해"라고 요청합니다(`Agent/docs/HARNESS.md`의 `프로젝트 종료 회고`).
12. 회고에서 나온 템플릿 반영 목록을 이 템플릿에 옮기고, `CHANGELOG.md`와 `TEMPLATE_VERSION`을 갱신합니다.
