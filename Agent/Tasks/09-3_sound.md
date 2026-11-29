# Task 09-3 - 사운드

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
GDD 9번 사운드 작업을 넣는다. 먹는 소리, 눕는 소리, 변신 "음매", 버튼 소리, 배경음악 1곡이 필수이고, 엄마 잔소리 음성은 선택이다.

## 구현 항목
- [x] 음식을 먹을 때, 누울 때, 변신할 때, 버튼을 누를 때 소리가 난다.
- [x] 배경음악 1곡이 흐른다.
- [x] 어떤 상황에 어떤 소리를 쓸지는 에디터 설정값으로 바꿀 수 있다.
- [x] 소리 파일의 출처와 라이선스가 기록되어 있다.

## 범위 밖
- 음량 설정 화면
- 엄마 잔소리 음성(2026-11-28 승인 시 선택 항목 제외 결정)

## 사전 전제
- task 02-1의 먹기·눕기, task 06-2의 화면 버튼, task 08-2의 변신 연출

## 구현 결과

- 음원 출처·라이선스: 외부 음원을 쓰지 않고 에이전트가 Python 표준 파형·포먼트 합성 스크립트(`Tools/Audio/setup_sounds.py`)로 44.1kHz 16-bit PCM `.wav` 원본 5종(`Data/Audio/`)을 직접 생성해 임포트했다. 외부 라이선스 없음.
- 제작한 사운드 에셋(`Content/Audio/`):
  - `SW_ELB_Eat` (`Data/Audio/SFX_Eat.wav`): 두 번 베어 무는 경쾌한 음식 먹기 효과음(`~0.40s`)
  - `SW_ELB_LieDown` (`Data/Audio/SFX_LieDown.wav`): 침구·소파 쿠션에 폭신하게 눕는 효과음(`~0.56s`)
  - `SW_ELB_TransformMoo` (`Data/Audio/SFX_TransformMoo.wav`): 성도 포먼트 합성 소 울음(`"음~매애~~!"`)과 변신 반짝임 차임 효과음(`~1.32s`)
  - `SW_ELB_ButtonClick` (`Data/Audio/SFX_ButtonClick.wav`): 깔끔한 원목 마림바 톤 UI 버튼 클릭 효과음(`~0.10s`)
  - `SW_ELB_BgmLazyRoom` (`Data/Audio/BGM_LazyRoom.wav`): 나른한 원룸 분위기의 120 BPM 8마디(16.0초) 심리스 루프 배경음악(`bLooping = true`)
  - `DA_ELB_SoundConfig` (`UELB_SoundConfigDataAsset`): 위 5종 사운드 에셋과 상황별 기본 음량 배율(`EatVolume`·`LieDownVolume`·`TransformVolume`·`ButtonVolume`·`BgmVolume`)을 에디터에서 바꿀 수 있는 데이터 에셋(`BP_ELB_GameMode`의 `Sound Config`에 지정)
- 사운드 재생 연결(`ELB_SoundConfigDataAsset.h/.cpp`, `ELB_AudioComponent.h/.cpp`, `ELB_GameMode.h/.cpp`, `UI/ELB_MenuWidgetBase.h/.cpp`):
  - `AELB_GameMode`에 `AudioComponent`(`UELB_AudioComponent`)와 `SoundConfig` 칸, 실제로 가구에 누웠을 때 알리는 `OnPlayerLaidDown` 이벤트를 추가했다.
  - 게임이 시작되면 `SW_ELB_BgmLazyRoom` 배경음악이 2D 루프로 자동 재생되고, 9끼 종료 후 밤 변신 연출에 들어가면 변신 소리가 또렷하게 들리도록 배경음악 음량이 낮아진다.
  - 음식 섭취 시(`OnFoodEaten`) 먹는 소리, 캐릭터가 침대·소파에 실제로 누운 순간(`OnPlayerLaidDown`) 눕는 소리, 3일차 밤 변신 순간(`OnTransformMoment`) `"음매"` 소리, 모든 화면의 버튼 클릭 시(`UELB_MenuWidgetBase::AddButton`) 버튼 클릭 소리가 난다.
- 확인용 콘솔 명령(`ELB.TestSound`, 개발 빌드 전용):
  - `ELB.TestSound Eat | Lie | Transform | Button | Bgm`: 지정한 소리를 즉시 시험 재생한다.
- 자동 테스트(`Tests/ELB_SoundTest.cpp`): `EatLyingBeingCow.Sound.AssetsAndTriggers` 추가(`DA_ELB_SoundConfig` 및 5종 음원 로드·재생 길이·루프 설정·`BP_ELB_GameMode` 연결, 시작 배경음악·버튼·먹기·누운 순간·밤 변신 재생 호출 검증, 총 17개 테스트).

## 수동 작업

없음. WAV 5종 합성, `Content/Audio` 임포트, `DA_ELB_SoundConfig` 생성 및 `BP_ELB_GameMode` 연결은 모두 `Tools/Audio/setup_sounds.py --apply`로 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행 후 `Content/Audio/DA_ELB_SoundConfig`와 `BP_ELB_GameMode`의 `Sound Config`에 5종 사운드(`Eat`, `LieDown`, `Transform`, `ButtonClick`, `BackgroundMusic`)가 지정되어 있고, `Session Frontend`에서 `EatLyingBeingCow` 자동화 테스트 17개(`Sound.AssetsAndTriggers` 포함)가 모두 통과하는지 확인한다.
  - (참고) 2026-11-29 Editor 정식 빌드 성공, `setup_sounds.py --apply` 적용 완료, 명령줄 자동화 테스트 17개 모두 통과.
- [x] 2. `L_Room`에서 PIE를 실행해 원룸 배경음악이 흐르고, 화면 버튼을 누를 때·음식을 먹을 때·침대나 소파에 실제로 누울 때·3일차 밤 변신 순간(`ELB.TestTransform Korea` 또는 9끼 종료)에 각각 알맞은 효과음(`"음매"` 포함)이 들리는지 확인한다(개별 시험: `ELB.TestSound Eat|Lie|Transform|Button|Bgm`).
  - (참고) 2026-11-29 `-game` 실행에서 시작 시 배경음악(`SW_ELB_BgmLazyRoom`), 버튼(`SW_ELB_ButtonClick`), 음식 2회 섭취(`SW_ELB_Eat` ×2), 침대에 실제로 누운 순간(`SW_ELB_LieDown`), 밤 변신 순간(`SW_ELB_TransformMoo`) 재생 호출 로그를 모두 확인했다. 실제 스피커 청취 감각은 사용자 확인이 가능하며, 확인 후 `Saved/SaveGames` 임시 저장 파일을 삭제했다.
- 2026-11-29 사용자가 소리가 잘 들린다고 확인하고 완료 처리를 결정함.
