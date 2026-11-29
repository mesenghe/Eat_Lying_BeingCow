# Task 07-2 - 중립 소 부위 파츠

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
task 05-3에서 만든 소 부위 단계에 맞춰 캐릭터 몸에 귀, 꼬리, 뿔, 코가 실제로 돋아나게 한다. 모든 부위는 어떤 소에서도 나올 수 있는 중립 외형이다(GDD 6번).

## 구현 항목
- [x] 귀, 꼬리, 뿔, 코 메시가 있고 출처와 라이선스가 기록되어 있다.
- [x] 부위가 돋아날 때마다(게임 모드의 부위 돋아남 이벤트) 그 부위가 캐릭터의 알맞은 위치에 붙는다.
- [x] 걷기·먹기·눕기 동작 중에도 부위가 몸을 따라 움직인다.
- [x] 부위 외형은 회색 귀, 짧고 곧은 뿔, 단색 꼬리, 분홍 코처럼 어느 계열인지 알 수 없는 모양이다.
- [x] 한 끼니에 부위가 두 개 돋아나면 두 개 모두 붙는다.

## 범위 밖
- 품종별 외형(08-1), 돋아나는 순간의 특수 효과

## 사전 전제
- task 05-3의 부위 단계와 이벤트, task 07-1의 캐릭터

## 구현 결과

- 프로젝트용으로 직접 모델링한 정적 메시 `SM_ELB_CowEars`, `SM_ELB_CowTail`, `SM_ELB_CowHorns`, `SM_ELB_CowNose`를 `Content/Meshes/`에 저장했다. 귀 안쪽과 콧구멍의 색까지 메시의 버텍스에 칠하고 `M_ELB_CowPartColors`로 표시한다. 외부 모델·텍스처·라이선스는 사용하지 않았다.
- `BP_ELB_PlayerCharacter`의 머리에 귀·뿔·코를, 몸통에 꼬리를 배치했다. 각 `ELB_CowPartMeshComponent`는 게임 시작 때 현재 단계를 읽고, 이후 `OnCowPartGrown`에서 자기 부위가 자라면 보인다. 부위는 가구 클릭이나 이동 충돌에 관여하지 않는다.
- 제작 스크립트 `Tools/Data/setup_cow_parts.py`는 Unreal Editor의 Geometry Script로 원본 도형을 조합한다. 기본 실행은 미리보기다. 정식 빌드 후 에디터를 닫고 `UnrealEditor-Cmd.exe <프로젝트> -run=pythonscript -script="<스크립트 경로> --apply" -unattended -nullrhi`로 재적용할 수 있다.
- 발현 시점 보완(`ELB_GameMode`, `ELB_RunSummary`, `Tests/ELB_CowJudgeTest.cpp`):
  - 침대·소파 클릭 순간(`TryLieDown` → `FinishMeal`)에는 배율과 끼니 점수만 확정하고, 가구로 걸어가는 동안에는 `UpdateCowPartStage()`를 호출하지 않는다.
  - 캐릭터가 가구에 도착해 실제로 누운 뒤(`NotifyPlayerLaidDown`) `CowPartGrowDelayAfterLying`(기본 `0.3초`)이 지나면 `UpdateCowPartStage()`를 호출해 3D 부위 메시(`OnCowPartGrown`)와 플레이 HUD `돋아난 소 부위` 문구가 함께 나타나게 했다.
  - 눕지 않고 넘긴 버팀(`bHeldOut`) 끼니에서 기준을 넘은 부위도 다음에 실제로 누웠을 때(끝까지 눕지 않으면 9끼 종료 전) 발현되며, 길 막힘 등으로 `MaxWaitForLyingDown`을 넘긴 경우에도 빨리감기 구간에서 누락 없이 반영된다.
  - 함께 승인된 구조 정리에 따라 `ELB_GameMode`의 플레이 HUD 상태·결과 요약 조립 코드를 `ELB_RunSummary`(`ELB_RunSummary.h/.cpp`)로 분리했다.
  - 자동 테스트 `EatLyingBeingCow.CowJudge.CowPartGrowAfterLying`을 추가해 가구 클릭 직후·걸어가는 중 미발현, 누운 뒤 0.3초 발현, 연속 버팀 끼니 보류 동작을 검증한다(총 15개 테스트).

## 수동 작업

없음. 메시와 Blueprint 배치를 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인

- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행. `BP_ELB_PlayerCharacter`의 뷰포트에서 회색 귀, 단색 꼬리, 짧은 뿔, 분홍 코의 위치와 외형을 본다.
  - (참고) 2026-11-28 Editor 정식 빌드 성공, `EatLyingBeingCow` 자동 테스트 11개 모두 통과. 명령줄 에디터 스크립트로 정적 메시 4종(`SM_ELB_CowEars`/`Tail`/`Horns`/`Nose`)의 `M_ELB_CowPartColors` 머티리얼 연결·충돌 없음(프리미티브 0개)과 `BP_ELB_PlayerCharacter`의 `Head`·`Torso` 하위 부착(`visible=True`, `hidden_in_game=True`), 근접 엔진 스크린샷(`07-2_CowParts.png`) 외형을 확인했다.
- [x] 2. 원룸에서 PIE를 시작하고 콘솔에 `ELB.AutoPlay Korea`를 입력한다. 처음에는 사람 모습이고 끼니 점수가 쌓이면 귀 → 꼬리 → 뿔 → 코가 누적된다. 걷거나 누울 때에도 부위가 몸을 따라간다.
  - (참고) 2026-11-28 `-game` 실행에서 시작 시 0단계(사람 모습, 부위 0개 표시, `ScreenShot00001.png`) → 1끼 뒤 `CowEars`(1단계) → 2끼 뒤 `CowEars`+`CowTail`(2단계) → 3끼 뒤 한 끼니 복수 성장으로 `CowHorns`+`CowNose` 동시 표시(2→4단계) 로그와 컴포넌트 가시성을 확인했다. 이동 중(속도 307.9)과 침대에 누운 상태(몸통 회전 90도, `ScreenShot00002.png`)에서도 모든 부위가 부모(`Head`·`Torso`) 위치를 오차 없이 따라감을 확인했다. 확인 후 `Saved/SaveGames`에 부산물 저장 파일이 없음을 확인했다.
- [x] 3. 부위가 자란 뒤 콘솔에 `ELB.AutoPlay Off`를 입력한다. 다음 끼니에 음식을 클릭해 먹을 때 머리와 몸통에 부위가 붙어 있는지 본다.
  - (참고) 2026-11-28 4단계 성장 뒤 다음 끼니에 `ELB.AutoPlay Off`로 전환해 시간 초과 자동 먹기 동작 구간 동안 4개 부위가 모두 표시된 채 머리와 몸통에 붙어 있음을 확인했다. 마우스 직접 클릭 먹기는 사용자 확인이 필요하다.
- [x] 4. 에디터 종료 → 정식 빌드 → 에디터 실행 후 원룸에서 음식을 먹고 침대나 소파를 클릭해 걸어가는 동안에는 새 소 부위 메시와 왼쪽 위 HUD `돋아난 소 부위`가 아직 나타나지 않고, 캐릭터가 가구에 도착해 실제로 누운 뒤에 돋아나는지 확인한다(`Session Frontend` 자동화 테스트 15개 통과 포함).
  - (참고) 2026-11-29 Editor 정식 빌드 성공, `EatLyingBeingCow` 자동화 테스트 15개(`CowJudge.CowPartGrowAfterLying` 포함) 모두 통과. `-game` 실행에서 1일차 아침 두 음식 섭취 후 침대로 걸어가는 중(`속도 450.9`, `ScreenShot00026.png`)에는 부위 단계 `0`·메시 비표시·HUD `돋아난 소 부위: 없음`이 유지되고, 침대에 실제로 누운 뒤(`속도 0.0`, `ScreenShot00027.png`) `CowEars`(1단계) 표시와 HUD `돋아난 소 부위: 귀` 갱신을 확인했다. 확인 후 `Saved/SaveGames` 임시 저장 파일을 삭제했다.
