# Task 03-1 - 음식 데이터와 소 판정

- 담당 에이전트: Claude
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
끼니마다 식탁에 나오는 음식을 GDD의 1차 음식 데이터에서 고르고, 먹은 음식과 눕기 배율로 계열 점수를 쌓아 9끼가 끝나면 어떤 소가 되었는지 판정해 텍스트로 보여 준다. 프로필 입력과 정식 결과 카드 전에 "먹고 눕고 소가 된다"는 핵심 루프를 처음부터 끝까지 확인하는 단계다.

## 구현 항목
- [ ] GDD 8번 `소 도감`의 1차 8개 계열과 1차 음식 27종, 1차 소 8종이 게임 데이터로 들어 있다. 음식마다 계열 태그 1~2개와 기본점수 10을 갖는다.
- [ ] 끼니마다 식탁의 음식 4개가 1차 음식 중에서 무작위로 정해지고, 한 끼니 안에서는 같은 음식이 겹치지 않는다.
- [ ] 플레이 중 화면에 식탁 위 음식 4개의 이름이 임시 텍스트로 보인다. 계열 태그, 계열 점수, 순위, 예상 결과는 보이지 않는다.
- [ ] 끼니의 눕기 배율이 확정되면 그 끼니에 먹은 음식 2개의 점수가 계열별로 쌓인다. 점수는 `기본점수 × 눕기 배율`이며, 태그가 2개인 음식은 기본점수를 반씩 나눈다.
- [ ] 9끼가 끝나면 모든 계열 점수의 합(소력)으로 판정한다. 100 미만은 사람 그대로, 100 이상 200 미만은 반인반소, 200 이상은 가장 높은 계열의 소가 된다.
- [ ] 소 순도(1위 계열 점수 ÷ 소력 × 100%)를 계산한다.
- [ ] 판정이 끝나면 결과 이름(소가 된 경우 소 이름과 나라), 소력, 순도가 화면에 임시 텍스트로 보인다.
- [ ] 판정이 끝나면 Output Log에 끼니별 획득 점수와 최종 계열 점수 전체, 판정 결과가 남는다.
- [ ] 판정 계산은 플레이 없이 숫자 입력만으로 결과를 확인할 수 있다.

## 범위 밖
- 별자리 행운 보정, 띠 보정, 나이 계수, 프로필 입력
- 목표 소 선택과 목표 계열 음식 등장 보장 규칙
- 잡종소, 황금소, 2차 계열 5개와 2차 음식·소
- 정식 결과 카드 UI, 결과 코멘트, 도감 저장
- 한국어·영어 전환과 언어 설정 화면
- 음식 메시·아이콘, 중립 소 부위 표시, 변신 연출
- 다시 하기

## 사전 전제
- task 02-1의 끼니 진행(9끼, 음식 4개 중 2개 먹기, 눕기 배율 확정)과 `BP_Table`의 음식 자리 4개

## 구현 결과

- C++
  - `ELB_GameTypes.h`: 계열 enum `EELB_CowCategory`(1차 8개), 음식 행 `FELB_FoodRow`(DisplayName, Tags, BaseScore), 소 행 `FELB_CowRow`(Category, CowName, Country), 눕기 배율 구간 `FELB_LieDownTier`(게임 모드에서 이동)
  - `ELB_CowJudge.h/.cpp`: 언리얼 객체에 의존하지 않는 순수 계산. 눕기 배율(게임 모드에서 이동), 음식 점수 누적, 소력·1위 계열·순도·결과 판정. 동점이면 enum 순서가 앞선 계열
  - `Tests/ELB_CowJudgeTest.cpp`: 자동 테스트 3개 `EatLyingBeingCow.CowJudge.LieDownMultiplier`, `.FoodScore`, `.Outcome`
  - `ELB_GameMode`: 음식·소 데이터 테이블 지정 칸(`Data`), 판정 기준값(`Judge`, 100/200), 끼니마다 음식 4개 무작위 출제, 배율 확정 시 점수 누적, 9끼 뒤 판정과 결과 표시
  - `ELB_DiningTable`: 임시 음식 이름 함수를 없애고, 자리의 메시 이름(Sphere 등)을 돌려주는 함수로 바꿈
- 데이터 원본: `Data/ELB_Foods.csv`(1차 음식 27종), `Data/ELB_Cows.csv`(1차 소 8종). 이름은 영어 FText이며 한국어와 String Table은 언어 설정 task에서 붙인다(GDD 변경 기록 2026-11-25).
- 화면 임시 텍스트: 플레이 중에는 식탁 음식 이름과 자리 모양만, 9끼 뒤에는 결과 이름·소력·순도를 보여 준다. 계열 점수는 Output Log에만 남긴다.

## 수동 작업

일괄 진행(2026-11-27 사용자 결정)에 따라 데이터 테이블 생성과 게임 모드 지정은 에이전트가 에디터 Python 스크립트로 처리했습니다. 사람이 할 수동 작업은 없습니다.

- 사용 스크립트: `Tools/Data/import_data_tables.py` (기본 실행은 미리보기, `--apply`일 때만 저장. 다시 실행하면 CSV 내용으로 테이블을 다시 채움)
- 실행 방법(에디터를 닫은 상태): `UnrealEditor-Cmd.exe Eat_Lying_BeingCow.uproject -run=pythonscript -script="Tools/Data/import_data_tables.py의 전체 경로 --apply" -unattended -nosplash -nullrhi`
- 만든 에셋: `/Game/Data/DT_Foods`(행 구조 `ELB_FoodRow`, 27행), `/Game/Data/DT_Cows`(행 구조 `ELB_CowRow`, 8행)
- 지정한 값: `BP_ELB_GameMode`의 `Food Table` = `DT_Foods`, `Cow Table` = `DT_Cows`
- CSV를 고친 뒤에는 위 명령을 다시 실행하면 테이블이 갱신됩니다.
- 이 작업을 위해 `.uproject`에 `PythonScriptPlugin`, `EditorScriptingUtilities` 플러그인을 켰습니다(2026-11-27 사용자 승인).
## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- 참고(06-2 이후): PIE를 시작하면 타이틀 화면이 먼저 나온다. 아래 확인은 콘솔(`~` 키)에 `ELB.QuickStart`를 입력해 바로 끼니를 시작하거나, `시작` → `다음` → `먹으러 가기`로 들어가서 한다. `Temporary Profile`을 바꿔 보는 확인은 `ELB.QuickStart`로 시작하거나 프로필 화면에 같은 값을 입력한다.
- 참고(06-4 이후): 9끼 뒤 왼쪽 위 영어 결과 텍스트 대신 결과 카드가 뜬다. 아래에서 화면 결과 텍스트로 확인하라는 값(소력, 별자리·띠·행운 계열 등)은 Output Log의 `판정 결과`·`판정에 쓴 프로필`·`목표 소` 줄로 확인한다. 플레이 중 정보는 왼쪽 위 플레이 HUD(한국어)로 보인다.
- [ ] 1. 에디터를 연다. Content Browser의 `Content/Data`에 `DT_Foods`, `DT_Cows`가 있고, `DT_Foods`를 열면 `Jjajangmyeon`의 `Tags`가 `Korea`, `China` 두 개다.
  - (참고) 2026-11-27 에이전트 명령줄 정식 빌드 성공. 스크립트 실행 결과 `DT_Foods` 27행·`DT_Cows` 8행, 가져오기 문제 0개, `Jjajangmyeon` 태그 `(Korea,China)`, `BP_ELB_GameMode` 지정 저장 확인
- [ ] 2. `Tools` → `Session Frontend` → `Automation` 탭에서 `EatLyingBeingCow`를 검색해 체크하고 `Start Tests`를 누르면, 테스트 3개(`LieDownMultiplier`, `FoodScore`, `Outcome`)가 모두 초록색(성공)이다.
  - (참고) 2026-11-27 에이전트 명령줄 자동 테스트 3개 모두 성공
- [ ] 3. PIE를 실행하면 화면 왼쪽 위에 끼니 정보 아래로 `Sphere: Bibimbap`처럼 모양과 음식 이름 4줄이 보인다. 계열 이름(Korea 등)이나 점수는 보이지 않는다.
- [ ] 4. 음식을 클릭하면 그 모양 줄에 `(eaten)`이 붙고, 끼니마다 음식 구성이 바뀌며 한 끼니 안에서 같은 음식이 두 번 나오지 않는다.
- [ ] 5. 한 계열 음식 위주로 먹고 매번 식후 2초 안에 누워 9끼를 마치면, 화면에 `Result: Hanwoo (Korea)`처럼 소 이름과 나라, `Cow power`, `purity`가 보인다.
- [ ] 6. 다시 PIE를 실행해 9끼 모두 눕지 않고 버티면 결과가 `Still human`이다.
- [ ] 7. PIE를 끄고 Output Log에서 `ELB_GameMode`를 검색하면 아래가 남아 있다.
  - 끼니마다 `끼니를 시작합니다. 음식: …`과 `끼니 종료 … 획득 점수: …` 줄
  - 마지막에 `계열 점수: …`(8개 계열 전부)와 `판정 결과: … / 소력 … / 1위 계열 … / 순도 …%` 줄
  - 한 끼니를 골라 손으로 계산했을 때 맞는다. 예: `Jjajangmyeon`과 `Sushi`를 먹고 x2.0이면 `Korea 10.0, Japan 20.0, China 10.0`
