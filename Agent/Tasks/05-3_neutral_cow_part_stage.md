# Task 05-3 - 중립 소 부위 단계

- 담당 에이전트: Claude
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
진행 중 소력이 기준에 닿을 때마다 중립 소 부위가 하나씩 돋아나는 단계를 계산하고, 단계가 바뀌는 순간을 캐릭터 쪽에서 받을 수 있게 한다. 부위 메시는 아직 없으므로 임시 표시로 확인한다.

## 구현 항목
- [x] 소력이 40, 80, 120, 160에 닿으면 각각 귀, 꼬리, 뿔, 코 단계가 된다. 기준값은 게임 모드 설정값으로 바꿀 수 있다.
- [x] 단계는 끼니의 점수가 쌓이는 순간에만 바뀌고, 한 번 오른 단계는 내려가지 않는다.
- [x] 단계가 바뀌면 플레이어 캐릭터 Blueprint에서 받을 수 있는 이벤트가 불린다(나중에 부위 메시를 붙이는 자리).
- [x] 플레이 중 임시 텍스트에 지금까지 돋아난 부위 이름이 보인다. 계열, 소력 숫자, 예상 결과는 보이지 않는다.
- [x] 단계 계산은 플레이 없이 숫자 입력만으로 확인할 수 있다(자동 테스트).

## 범위 밖
- 귀·꼬리·뿔·코 메시와 붙이는 위치
- 최종 변신 외형과 연출

## 사전 전제
- task 03-1의 계열 점수 누적

## 구현 결과

- `ELB_GameTypes.h`: 부위 enum `EELB_CowPart`(Ears, Tail, Horns, Nose)
- `ELB_CowJudge`: 소력 합계 `GetCowPower`, 부위 단계 `GetCowPartStage`(기준값 중 소력 이하인 개수)
- `ELB_GameMode`
  - `Cow Parts` 항목에 `Cow Part Thresholds`(40, 80, 120, 160)
  - 끼니 점수가 쌓일 때마다 단계를 다시 계산하고, 새로 돋아난 부위마다 이벤트 `On Cow Part Grown`(Part, Stage)을 부름. 한 끼니에 기준을 두 개 넘으면 두 번 불림
  - Blueprint에서 읽을 수 있는 `Get Cow Part Stage`
  - 캐릭터 Blueprint는 이번에 고치지 않았다. 부위 메시를 붙이는 task에서 `BP_ELB_PlayerCharacter`가 게임 모드의 `On Cow Part Grown`에 연결한다.
- 화면: 끼니 정보 아래 `Cow parts: none` → `Cow parts: Ears, Tail`처럼 돋아난 부위 이름만 보임
- Output Log: `소 부위가 돋아났습니다: Ears (1/4)`
- 자동 테스트: `EatLyingBeingCow.CowJudge.CowPartStage`

## 수동 작업

없음.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [ ] 1. 에디터를 열고 `BP_ELB_GameMode`의 `Cow Parts` 항목에 `Cow Part Thresholds` 4개(40, 80, 120, 160)가 보인다.
  - (참고) 2026-11-27 정식 빌드 성공
- [ ] 2. `Session Frontend`에서 `EatLyingBeingCow` 테스트 10개가 모두 성공한다.
  - (참고) 2026-11-27 명령줄 자동 테스트 10개 모두 성공
- [ ] 3. PIE를 시작하면 화면에 `Cow parts: none`이 보이고, 매번 빨리 누우며 먹다 보면 끼니가 끝날 때 `Ears` → `Tail` → `Horns` → `Nose` 순서로 늘어난다. 같은 때 Output Log에 `소 부위가 돋아났습니다` 줄이 남는다.
  - (참고) 2026-11-27 화면 없는 실행(클릭 없음, 소력 57)에서 `Ears (1/4)` 한 번 확인
- [ ] 4. 화면에는 부위 이름만 있고 소력 숫자, 다음 기준까지 남은 값, 계열 이름은 보이지 않는다.
