# Architecture

## 목적
이 문서는 AI 에이전트가 파일을 만들거나 이동할 때 폴더 책임, 파일 배치, Unreal 자산 배치 규칙을 확인하는 기준 문서입니다.

## 구조 원칙

- Unreal C++ 코드, Blueprint 자산, 맵, 문서 책임을 분리합니다.
- 지금 필요한 범위에서만 구조를 확장합니다.
- 파일과 자산의 이름 규칙은 `docs/STYLEGUIDE.md`의 `이름 규칙`을 따릅니다.

## 공통 폴더 책임

- `Agent/`: 에이전트 운영 문서 전체
  - `Agent/PROJECT.md`: 프로젝트 기본 사실
  - `Agent/docs/`: 하네스 문서와 작업 규칙, 기록 문서
  - `Agent/Tasks/`: 개별 task 문서와 task 양식
  - `Agent/Design/`: GDD와 여러 task가 함께 참조하는 설계 문서, `guides/`의 에디터 작업 참고 가이드
- `Source/`: C++ 코드
- `Content/`: Blueprint, 맵, 애니메이션, 모델, 머티리얼, 사운드, UI 등 Unreal 자산
- `Config/`: Unreal 프로젝트 설정
- `Tools/`: 에이전트와 사람이 함께 쓰는 보조 스크립트
  - `Tools/package_windows.ps1`: Windows Development/Shipping 패키징, 실행별 결과 폴더 분리, 소요 시간·용량 기록, `-Zip` 배포 압축
  - `Tools/Release/`: 배포 압축 스크립트(`make_release_zip.ps1`)와 배포판 안내문(`README_KR.txt`)
  - `Tools/Docs/check_docs.ps1`: 문서 정합성 검사

## 현재 프로젝트 폴더 책임과 구조

<!-- 새 프로젝트 시작 시 이 구역의 항목을 초기화한다. -->
<!-- 작성 규칙:
- 폴더 단위로 책임을 적고, 폴더마다 구조를 이해하는 데 필요한 대표 파일만 예시로 적는다.
- task 문서 목록은 적지 않는다. task 목록은 docs/PLANS.md 작업리스트가 유일한 기록처다.
- C++ 파일 하나하나의 설명은 적지 않는다. 클래스 책임은 각 헤더 상단 주석(docs/STYLEGUIDE.md)에 둔다.
-->

- `Source/Eat_Lying_BeingCow/`: 게임 모듈 C++. 플레이어 조작·캐릭터, 결과 소 외형 표시, 시간대 조명과 3일차 밤 변신 연출, 사운드 데이터 에셋·재생, 끼니 진행과 HUD·결과 요약 조립, 원룸 오브젝트의 공통 동작, 데이터 형식, 판정·프로필·출제 계산, 저장 (예: `ELB_PlayerController`, `ELB_PlayerCharacter`, `ELB_DisplayCow`, `ELB_RoomLightingComponent`, `ELB_TransformComponent`, `ELB_AudioComponent`, `ELB_SoundConfigDataAsset`, `ELB_GameMode`, `ELB_RunSummary`, `ELB_RoomObject`, `ELB_DiningTable`, `ELB_GameTypes`, `ELB_CowJudge`, `ELB_ProfileCalc`, `ELB_MealPicker`, `ELB_MealHistory`, `ELB_TableViewComponent`, `ELB_SaveSubsystem`)
- `Source/Eat_Lying_BeingCow/UI/`: 화면 흐름을 맡는 HUD와 위젯 에셋 없이 C++로 만드는 화면 위젯 (예: `ELB_HUD`, `ELB_MenuWidgetBase`, `ELB_TitleWidget`)
- `Source/Eat_Lying_BeingCow/Tests/`: 에디터 Session Frontend에서 실행하는 자동 테스트 (예: `ELB_CowJudgeTest`, `ELB_ProfileCalcTest`)
- `Data/`: 데이터 테이블의 CSV 원본. 에디터에서 Content의 Data 폴더로 가져와 데이터 테이블 에셋을 만든다 (예: `ELB_Foods.csv`, `ELB_Cows.csv`)
- `Content/Maps/`: 레벨 (예: `L_Room`)
- `Content/Blueprints/`: C++ 클래스를 상속한 Blueprint와 게임 모드, 캐릭터 (예: `BP_ELB_GameMode`, `BP_Table`)
- `Content/Input/`: Enhanced Input 액션과 매핑 컨텍스트 (예: `IA_Click`, `IMC_Default`)
- `Content/Materials/`: 프로젝트 공용 머티리얼과 결과 소 털·무늬 머티리얼 (예: `M_ELB_SolidColor`, `M_ELB_CowCoat`, `M_ELB_CowPartColors`)
- `Content/Meshes/`: 게임에서 사용하는 제작 메시 (예: 플레이어의 중립 소 부위, 결과 소 기본 메시와 품종 파츠, 식탁 접시와 1차 음식 27종 3D 메시, 원룸 가구·창문 소품)
- `Content/Data/`: `Data/`의 CSV에서 가져온 데이터 테이블 (예: `DT_Foods`, `DT_Cows`)
- `Content/StringTables/`: 화면 문구 원문 테이블 CSV. 게임 모듈이 시작할 때 등록한다 (예: `ST_Foods.csv`, `ST_UI.csv`)
- `Content/Localization/`: 현지화 수집·번역·컴파일 결과(언어별 Game.po, Game.locres). `Tools/Localization/run_localization.ps1`이 만든다
- `Content/UI/`: 화면에 쓰는 도감 초상·국기·음식 그림 텍스처. 경로로 불러오므로 폴더 전체를 패키지에 넣는다 (예: `T_ELB_Flag_Korea`, `T_ELB_Food_Sushi`)
- `Content/Fonts/`: 글꼴 면 에셋 (예: `FF_NotoSansKR_Regular`)
- `Content/Audio/`: 효과음·배경음악 `SoundWave` 에셋과 사운드 설정 데이터 에셋 (예: `DA_ELB_SoundConfig`, `SW_ELB_Eat`, `SW_ELB_BgmLazyRoom`)
- `Data/Localization/`: 한국어 번역 원본 CSV (예: `ELB_Korean.csv`)
- `Data/Fonts/`: 글꼴 원본 파일과 라이선스 원문 (예: `NotoSansKR-Regular.otf`, `OFL.txt`)
- `Data/UI/`: 화면 그림의 PNG 원본 (예: `Flag_Korea.png`, `Food_Sushi.png`)
- `Data/Audio/`: 직접 합성한 효과음·배경음악 WAV 원본 (예: `SFX_Eat.wav`, `BGM_LazyRoom.wav`)
- `Tools/Localization/`: 현지화 실행과 번역 채우기 스크립트 (예: `run_localization.ps1`, `apply_korean_po.py`)
- `Tools/Data/`: 데이터 테이블 가져오기와 Blueprint 기본값 지정용 에디터 Python 스크립트, 데이터 CSV 생성 스크립트, 글꼴 가져오기, 국기·음식 그림 만들기 (예: `import_data_tables.py`, `import_fonts.py`, `setup_flags.py`)
- `Tools/Audio/`: WAV 음원 합성·임포트와 사운드 데이터 에셋 연결용 에디터 Python 스크립트 (예: `setup_sounds.py`)


## 권장 파일 배치

- 파일은 먼저 `## 공통 폴더 책임`과 `## 현재 프로젝트 폴더 책임과 구조`에 기록된 폴더 책임을 기준으로 배치합니다.
- 같은 성격의 파일은 기존에 정의된 책임 폴더를 우선 재사용합니다.

## 변경 원칙

- 파일이 기존에 정의된 책임 폴더로 배치할 수 없으면 새 폴더를 생성한 뒤 배치합니다.
- 새 폴더, 새 플러그인, 새 모듈, 대규모 리팩터링 같은 task 범위 밖 변경의 금지와 승인 절차는 `docs/WORKFLOW.md`의 `진행 제약`을 따릅니다.
- 새 폴더를 생성하면 `## 현재 프로젝트 폴더 책임과 구조`에 해당 폴더와 역할을 추가합니다.
- 기존 폴더의 대표 파일 구성이 바뀌어 위 설명이 실제와 달라지면, 해당 폴더의 대표 파일 예시를 실제 구조에 맞게 갱신합니다.
