# Task 06-1 - 언어 전환과 한국어 문구

- 담당 에이전트: Claude
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
GDD 9번 현지화 방침대로 음식·소 이름을 번역 가능한 문구 테이블로 옮기고 한국어 번역을 붙여, 한국어와 영어를 바꿔 볼 수 있게 한다. 설정 화면은 다음 task에서 만들므로 이번에는 임시 전환 방법으로 확인한다.

## 구현 항목
- [x] 음식 27종과 소 8종, 특수 결과(사람 그대로, 반인반소, 잡종소, 황금소)의 이름이 String Table을 통해 표시된다.
- [x] 위 문구 전부에 한국어 번역이 있다.
- [x] 언어를 한국어 / English로 바꾸는 기능이 있고, 바꾼 값은 task 05-4의 언어 설정값으로 저장된다. 게임을 다시 켜면 저장된 언어로 시작한다.
- [x] 설정 화면 전까지 쓸 임시 전환 방법(콘솔 명령 등)이 있다.
- [x] 한국어로 바꿨을 때 위젯 글자가 깨지지 않는 글꼴을 쓴다.

## 범위 밖
- 설정 화면과 타이틀 화면
- 결과 코멘트·운세 문구(해당 화면 task에서 함께 추가)
- 영어 문구 검수(GDD 11일차)

## 사전 전제
- task 03-1의 음식·소 데이터, task 05-4의 언어 설정 저장

## 구현 결과

- 문구 테이블(String Table): `Content/StringTables/ST_Foods.csv`(27), `ST_Cows.csv`(소 8 + 나라 8), `ST_Zodiacs.csv`(12), `ST_UI.csv`(특수 결과 4종, "소 이름 (나라)" 형식). 게임 모듈(`Eat_Lying_BeingCow.cpp`)이 시작할 때 `LOCTABLE_FROMFILE_GAME`으로 등록한다.
- 데이터 CSV의 이름 칸(`DisplayName`, `CowName`, `Country`)을 `LOCTABLE("ST_…", "키")` 참조로 바꾸고 데이터 테이블을 다시 가져왔다. 게임 모드의 결과 이름도 `ST_UI`에서 가져온다.
- 한국어 번역: 원본은 `Data/Localization/ELB_Korean.csv`(60개). `Tools/Localization/run_localization.ps1`이 수집 → 내보내기 → `apply_korean_po.py`로 번역 채우기 → 가져오기 → 컴파일을 차례로 돌려 `Content/Localization/Game/{en,ko}/Game.locres`를 만든다. 설정은 `Config/Localization/Game_*.ini`.
- 언어 전환(`ELB_SaveSubsystem`): 시작할 때 저장된 언어를 적용하고, `Set Language`나 임시 콘솔 명령 `ELB.Language Korean` / `ELB.Language English`로 바꾸면 바로 적용·저장한다. PIE에서는 에디터 화면 언어는 그대로 두고 게임 문구만 바꾼다(게임 언어 미리 보기).
- 글꼴: Noto Sans KR Regular·Bold(SIL OFL 1.1, 출처 `github.com/notofonts/noto-cjk`의 `Sans/SubsetOTF/KR`)를 `Data/Fonts/`에 두고 `Tools/Data/import_fonts.py`로 `/Game/Fonts/FF_NotoSansKR_Regular`, `FF_NotoSansKR_Bold` 글꼴 면 에셋을 만들었다. 라이선스 원문은 `Data/Fonts/OFL.txt`.
  - 두 굵기를 묶는 글꼴(Font) 에셋은 Python에서 구성할 수 없어 만들지 않았다. 위젯이 처음 생기는 task 06-2에서 C++ 위젯이 이 글꼴 면을 받아 쓴다. 이번 task에는 위젯이 없어 화면 글자 확인은 06-2 결과 확인에서 한다.
  - 글꼴 가져오기는 에디터 화면이 필요해 `UnrealEditor.exe … -ExecutePythonScript="… --apply --quit"`로 에디터를 잠깐 띄워 실행한다.
- 패키징 설정(`Config/DefaultGame.ini`): 포함 언어 en·ko, `Content/StringTables` 폴더를 함께 포함
- 승인 목록 밖 변경: 문구 테이블 등록 위치로 게임 모듈 파일 `Eat_Lying_BeingCow.cpp`(등록 4줄), 패키징 설정 `Config/DefaultGame.ini`(4줄)를 고쳤다. 같은 task 목적 안의 작은 변경이라 따로 멈추지 않고 진행했고, 완료 보고에 알린다.
- 알려진 한계: 화면 왼쪽 위 임시 디버그 텍스트는 엔진 디버그 글꼴이라 한국어가 네모로 보인다. 임시 텍스트는 06-3·06-4에서 정식 위젯으로 바뀐다. 한국어 확인은 Output Log로 한다.

## 수동 작업

없음.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- 참고(06-2 이후): PIE를 시작하면 타이틀 화면이 먼저 나온다. 아래 확인은 콘솔(`~` 키)에 `ELB.QuickStart`를 입력해 바로 끼니를 시작하거나, `시작` → `다음` → `먹으러 가기`로 들어가서 한다. `Temporary Profile`을 바꿔 보는 확인은 `ELB.QuickStart`로 시작하거나 프로필 화면에 같은 값을 입력한다.
- [ ] 1. 에디터를 열면 Content Browser에 `Content/Fonts`(`FF_NotoSansKR_Regular`, `FF_NotoSansKR_Bold`)와 `Content/Localization/Game`(`en`, `ko` 폴더)이 보인다. `DT_Foods`를 열면 `Display Name`이 `Milk`처럼 영어 원문으로 보인다.
  - (참고) 2026-11-27 정식 빌드 성공, 데이터 테이블 다시 가져오기 문제 0개, 번역 60개 채움과 컴파일 성공
- [ ] 2. `Session Frontend`에서 `EatLyingBeingCow` 테스트 11개가 모두 성공한다.
  - (참고) 2026-11-27 명령줄 자동 테스트 11개 모두 성공
  - (참고) 2026-11-27 명령줄 자동 테스트 11개 모두 성공(06-4 기준)
- [ ] 3. PIE를 실행하고 `` ` ``(물결표 키)로 콘솔을 열어 `ELB.Language Korean`을 입력하면 Output Log에 `화면 언어 Korean(ko) 적용. 예: 짜장면, 반인반소`가 남는다. 에디터 메뉴 글자는 바뀌지 않는다.
  - (참고) 2026-11-27 화면 없는 게임 실행에서 같은 명령으로 `짜장면, 반인반소`, 판정 `사람 그대로`, `목표 소 한우 (한국)` 확인
- [ ] 4. 이어서 끼니를 진행하면 Output Log의 `끼니를 시작합니다. 음식: …`이 `비빔밥, 피자`처럼 한국어로 나온다.
  - (참고) 2026-11-27 `ELB.Language Korean` 뒤 끼니 로그가 `짜장면, 떡볶이`처럼 한국어
- [ ] 5. PIE를 끄고 다시 실행하면 Output Log의 `도감 기록을 불러왔습니다 … 언어 Korean`과 `화면 언어 Korean(ko) 적용`이 보인다(저장된 언어로 시작). 확인 뒤 `ELB.Language English`로 되돌리면 `Jjajangmyeon, Half cow`로 돌아온다.
  - (참고) 2026-11-27 저장된 언어로 시작(5번 재실행 중 유지 확인), `ELB.Language English`로 바꾸면 `Jjajangmyeon, Half cow`. 남은 것: PIE에서 에디터 메뉴 글자가 바뀌지 않는지는 에디터 안에서만 확인 가능
