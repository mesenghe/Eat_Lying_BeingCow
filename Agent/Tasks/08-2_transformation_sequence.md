# Task 08-2 - 3일차 밤 변신 연출

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
9끼가 끝나면 3일차 밤이 되고, 캐릭터가 판정 결과의 모습으로 바뀌는 연출 뒤에 결과 카드가 뜨게 한다. 품종 특징은 이 순간에만 공개된다(GDD 6번).

## 구현 항목
- [x] 9끼가 끝나면 방이 밤 분위기로 바뀌고 짧은 변신 연출이 나온 뒤 결과 카드가 뜬다.
- [x] 소가 된 결과는 캐릭터 자리에 그 소의 외형(08-1)이 나타난다.
- [x] 사람 그대로는 캐릭터가 그대로 남고, 반인반소는 사람과 소가 섞인 모습(돋아난 중립 부위 유지 등)으로 끝난다.
- [x] 변신 순간에 소리를 낼 자리가 있다(실제 소리는 09-3).
- [x] 연출은 몇 초 안에 끝나고, 결과 카드의 다시 하기는 지금처럼 동작한다.

## 범위 밖
- 잡종소·황금소 전용 외형(08-3), 소마다 다른 연출과 코멘트(GDD 11번 선택 항목)

## 사전 전제
- task 06-4의 결과 카드, task 07-1·07-2의 캐릭터와 부위, task 08-1의 결과 소 외형

## 구현 결과

- 연출 컴포넌트 분리(`ELB_TransformComponent.h/.cpp` 새로 만듦, `AELB_GameMode`의 `TransformComponent`로 부착):
  - 게임 모드의 9끼 판정 종료 알림(`OnRunFinished`)을 받아 약 `2.4`초(`NightLeadInSeconds` `0.9`초 + `PostTransformHoldSeconds` `1.5`초) 동안 3일차 밤 변신 연출을 진행한 뒤 `OnSequenceFinished`를 알리면 `ELB_HUD`가 결과 카드를 띄운다.
  - 밤 분위기 전환: 맵의 `DirectionalLight`·`SkyLight`·`ExponentialHeightFog`를 어두운 달빛 색·세기로 바꾸고, 캐릭터 앞쪽 위에서 비추는 보조 조명과 무대 연출 카메라(`SetViewTargetWithBlend`)로 시선을 모은다.
  - 결과별 외형 전환:
    - 소 결과(`Cow` 및 08-3 전의 `Hybrid`·`Golden`): 플레이어 캐릭터를 숨기고 같은 무대 자리에 `BP_ELB_DisplayCow`를 스폰해 `TopCategory`의 소 외형을 탄성 팝(`0.35 → 1.12 → 1.0`)으로 보여 준다.
    - 반인반소(`HalfCow`): 캐릭터 몸에 돋아난 중립 소 부위(`07-2`)를 그대로 유지한 채 보여 준다.
    - 사람 그대로(`Human`): 돋아났던 임시 중립 소 부위를 모두 숨기고 온전한 사람 모습으로 마친다.
  - 효과음 연결 자리: 변신 순간에 `TransformSound`(`EditDefaultsOnly`, 지정 시 `PlaySound2D`) 재생과 `OnTransformMoment` 델리게이트 호출을 두어 `09-3`에서 바로 연결할 수 있게 했다.
- 캐릭터·HUD 연동:
  - `ELB_PlayerCharacter`: 침대·소파에 누운 채 9끼가 끝났더라도 엔딩 무대 위치에 서 있는 자세로 세우는 `PrepareForEnding`, 사람 그대로용 `HideNeutralCowParts`, 확인용 `ShowNeutralCowPartsUpTo` 추가.
  - `ELB_HUD`: 판 시작 시 `TransformComponent->OnSequenceFinished`에 `ShowResult`를 연결해 연출이 끝난 뒤 결과 카드가 열리게 변경. `다시 하기`(`RestartGame`)는 기존과 같이 맵을 다시 열어 조명·카메라·캐릭터·화면을 초기화한다.
- 확인용 콘솔 명령(`ELB.TestTransform`, `#if !UE_BUILD_SHIPPING` 개발 빌드 전용):
  - `ELB.TestTransform Korea` (또는 `Dairy`~`Italy`): 9끼를 기다리지 않고 지정한 계열 소로 변신하는 3일차 밤 연출과 결과 카드를 바로 실행한다.
  - `ELB.TestTransform HalfCow`: 반인반소(중립 소 부위 유지) 밤 연출과 결과 카드를 실행한다.
  - `ELB.TestTransform Human`: 사람 그대로(중립 소 부위 숨김) 밤 연출과 결과 카드를 실행한다.

## 수동 작업

없음. 기존 `BP_ELB_GameMode`가 `ELB_GameMode`를 상속하므로 정식 빌드만으로 `TransformComponent`가 자동 포함된다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행. `Session Frontend`에서 `EatLyingBeingCow` 자동화 테스트 12개가 모두 통과한다.
  - (참고) 2026-11-29 Editor 정식 빌드 성공, 명령줄 자동화 테스트 12개 모두 통과.
- [x] 2. `L_Room`에서 PIE를 시작하고 콘솔에 `ELB.AutoPlay Korea`를 입력해 9끼를 끝까지 진행하면, 방이 어두운 밤 분위기로 바뀌고 캐릭터 자리에 한우 외형이 나타나는 짧은 연출 뒤 결과 카드가 뜬다.
  - (참고) 2026-11-29 `-game`에서 9끼 자동 진행 뒤 밤 조명 전환(`DirectionalLight` 세기 `0.25`)·한우(`Korea`) 스폰·캐릭터 숨김(`ScreenShot00011.png`) 및 `1.5`초 뒤 결과 카드 전환(`ScreenShot00012.png`)을 확인했다. 확인 후 `Saved/SaveGames`의 임시 저장 파일을 삭제했다.
- [x] 3. 콘솔에 `ELB.TestTransform HalfCow`와 `ELB.TestTransform Human`을 각각 입력해 반인반소는 중립 소 부위가 붙은 모습으로, 사람 그대로는 부위 없는 사람 모습으로 밤 연출 뒤 결과 카드가 뜨는지 확인하고, 결과 카드의 `다시 하기` 버튼을 누르면 밝은 원룸 타이틀 화면으로 돌아오는지 확인한다.
  - (참고) 2026-11-29 `-game`에서 `ELB.TestTransform HalfCow`(중립 부위 3개 표시 유지, `ScreenShot00013.png`)와 `ELB.TestTransform Human`(중립 부위 0개 표시, `ScreenShot00014.png` → 결과 카드 `ScreenShot00015.png`)을 확인했다. `다시 하기` 버튼 직접 클릭은 사용자 확인이 필요하다.
