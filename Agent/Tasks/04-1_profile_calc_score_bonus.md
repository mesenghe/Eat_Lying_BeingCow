# Task 04-1 - 프로필 계산과 판정 보정

- 담당 에이전트: Claude
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
양력 생년월일과 띠 계산 기준으로 별자리, 띠, 나이, 행운 계열을 계산하고, 그 결과를 9끼 점수에 보정으로 넣는다. 프로필 입력 화면은 아직 없으므로 게임 모드의 임시 설정값으로 프로필을 넣어 판정까지 확인한다.

## 구현 항목
- [x] 양력 생년월일로 별자리를 정한다. 경계 날짜는 GDD 9번 `별자리 → 행운 계열` 표를 따른다.
- [x] 별자리마다 행운 계열이 정해진다. 2차 계열이 없는 지금은 GDD의 MVP 임시 행운 계열을 쓴다.
- [x] 띠를 두 기준으로 계산할 수 있다: 양력 연도 기준(1월 1일부터 새 띠), 음력 설 기준(그해 설날부터 새 띠).
- [x] 음력 설 기준에 쓸 설날 양력 날짜표가 1920~2026년 범위로 들어 있다.
- [x] 생년월일과 오늘 날짜로 만 나이를 계산하고, 나이 계수(19세 이하 ×0.8, 20~39세 ×1.0, 40~59세 ×1.2, 60세 이상 ×1.4)를 정한다.
- [x] 눕기 배율의 시간 구간(초)과 식후 최대 시간에 나이 계수가 곱해진다.
- [x] 음식 점수가 `기본점수 × 눕기 배율 × 행운 보정 × 띠 보정`으로 쌓인다. 행운 계열 태그에만 ×1.5, 소띠면 전체 ×1.1이다.
- [x] 별자리·띠·나이·보정 계산은 플레이 없이 숫자 입력만으로 확인할 수 있다(자동 테스트).
- [x] 프로필 입력 화면 전까지 쓸 임시 프로필(생년월일, 성별, 띠 기준)을 게임 모드 설정값으로 바꿀 수 있다.
- [x] 판정 로그와 결과 임시 텍스트에 별자리, 띠, 행운 계열이 함께 나온다. 나이와 나이 계수는 Output Log에만 남긴다.

## 범위 밖
- 프로필 입력 화면, 운세 카드 화면
- 띠별 결과 코멘트, 성별에 따른 결과 이름·코멘트
- 황금소 판정(소띠 조건 포함)

## 사전 전제
- task 03-1의 판정 계산과 음식·소 데이터 테이블

## 구현 결과

- C++
  - `ELB_GameTypes.h`: 별자리 `EELB_ZodiacSign`, 띠 `EELB_ChineseZodiac`, 띠 기준 `EELB_ZodiacYearBasis`, 성별 `EELB_Gender`, 별자리 행 `FELB_ZodiacRow`, 설날 행 `FELB_LunarNewYearRow`, 프로필 `FELB_PlayerProfile`, 나이 구간 `FELB_AgeTier`
  - `ELB_ProfileCalc.h/.cpp`: 별자리, 띠 연도(양력/음력 설), 띠, 만 나이, 나이 계수, 배율 구간 늘이기, 데이터 테이블로 전체 계산(`Evaluate`)
  - `ELB_CowJudge`: 점수 보정 `FELB_ScoreBonus`(행운 계열 몫 ×1.5, 소띠 전체 ×1.1)를 음식 점수에 곱함
  - `ELB_GameMode`: `Data`에 `Zodiac Table`, `Lunar New Year Table` 칸, `Profile`에 `Temporary Profile`, `Age Tiers`, `Over Age Time Scale`, `Lucky Category Multiplier`, `Ox Year Multiplier`. 판 시작에 프로필을 계산해 보정과 나이 계수를 적용한 배율 구간·식후 최대 시간을 씀
  - 자동 테스트: `EatLyingBeingCow.ProfileCalc.ZodiacSign`, `.ChineseZodiac`, `.Age`, `CowJudge.FoodScore`에 보정 사례 추가
- 데이터
  - `Data/ELB_Zodiacs.csv`: GDD 표의 시작 날짜와 MVP 임시 행운 계열
  - `Data/ELB_LunarNewYear.csv`: 1920~2026년 설날 107행. `Tools/Data/make_lunar_new_year_csv.py`로 천문 계산해 만들었고, 알려진 설날 38개(1985·1997년 같은 특이한 해 포함)와 모두 일치해야만 파일을 씀
  - `/Game/Data/DT_Zodiacs`(12행), `/Game/Data/DT_LunarNewYear`(107행)를 `Tools/Data/import_data_tables.py`로 만들고 `BP_ELB_GameMode`에 지정
- 성별은 값만 받고 이번 task에서는 로그에만 남긴다.
- 생년월일이 없는 날짜(예: 2월 30일)면 경고를 남기고 보정 없이(나이 계수 1.0) 진행한다.

## 수동 작업

없음. 데이터 테이블 생성과 게임 모드 지정은 에이전트가 스크립트로 처리했습니다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- 참고(06-2 이후): PIE를 시작하면 타이틀 화면이 먼저 나온다. 아래 확인은 콘솔(`~` 키)에 `ELB.QuickStart`를 입력해 바로 끼니를 시작하거나, `시작` → `다음` → `먹으러 가기`로 들어가서 한다. `Temporary Profile`을 바꿔 보는 확인은 `ELB.QuickStart`로 시작하거나 프로필 화면에 같은 값을 입력한다.
- 참고(06-4 이후): 9끼 뒤 왼쪽 위 영어 결과 텍스트 대신 결과 카드가 뜬다. 아래에서 화면 결과 텍스트로 확인하라는 값(소력, 별자리·띠·행운 계열 등)은 Output Log의 `판정 결과`·`판정에 쓴 프로필`·`목표 소` 줄로 확인한다. 플레이 중 정보는 왼쪽 위 플레이 HUD(한국어)로 보인다.
- [ ] 1. 에디터를 열면 `Content/Data`에 `DT_Zodiacs`(12행), `DT_LunarNewYear`(107행)가 있다. `BP_ELB_GameMode`의 `Class Defaults`에서 `Data` 칸 4개가 모두 채워져 있고, `Profile` 항목에 `Temporary Profile`이 보인다.
  - (참고) 2026-11-27 정식 빌드 성공, 데이터 테이블 가져오기 문제 0개
- [ ] 2. `Tools` → `Session Frontend` → `Automation`에서 `EatLyingBeingCow`를 실행하면 테스트 6개가 모두 성공한다.
  - (참고) 2026-11-27 명령줄 자동 테스트 6개 모두 성공
- [ ] 3. 기본 임시 프로필(2000-01-01, 양력 기준)로 PIE를 실행하면 Output Log에 `프로필: … 별자리 Capricorn, 행운 계열 Dairy, 띠 Dragon / 만 26세, 나이 계수 x1.0 (식후 최대 10.0초)` 줄이 있다. 9끼 뒤 화면 결과 아래에 `Zodiac Capricorn, year of the Dragon, lucky Dairy`가 보인다.
  - (참고) 2026-11-27 화면 없이 게임을 빠르게 돌려 클릭 없이 9끼가 끝나고 위 프로필로 판정 로그가 남는 것을 확인
- [ ] 4. `BP_ELB_GameMode`의 `Temporary Profile`을 바꿔 PIE를 실행하고 Output Log의 `프로필:` 줄을 본다. 확인 뒤에는 원래 값(2000, 1, 1, Female, Solar Year)으로 되돌린다.
  - `1985`, `2`, `19`, `Lunar New Year` → 띠 `Rat`(설 전날이라 전년도)
  - `1985`, `2`, `20`, `Lunar New Year` → 띠 `Ox`와 `(소띠 보정)`, 만 41세 `나이 계수 x1.2 (식후 최대 12.0초)`
  - `2010`, `6`, `1` → 만 16세 `나이 계수 x0.8 (식후 최대 8.0초)`, 별자리 `Gemini`, 행운 계열 `USA`
- [ ] 5. 4번의 `1985-02-20` 프로필(물고기자리, 행운 계열 UK, 소띠)로 `Fish and Chips`를 먹고 식후 2초 안에 누우면, 그 끼니 로그의 획득 점수에서 UK 몫이 `10 × 2.0 × 1.5 × 1.1 = 33.0`이 된다(같이 먹은 다른 음식 몫은 더해짐).
