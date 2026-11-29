# Task 09-1 - 음식 표현

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
식탁의 음식 자리를 지금의 도형(공·원뿔·원기둥·상자)에서 실제 음식 모습으로 바꾼다. 플레이어가 음식 이름과 생김새로 계열을 추측할 수 있어야 한다(GDD 6번). 표현 방식은 승인 때 정한다(3D 메시 또는 접시 위 아이콘 카드).

## 구현 항목
- [x] 1차 음식 27종이 각각 알아볼 수 있는 모습으로 식탁에 놓인다. 그림·메시의 출처와 라이선스가 기록되어 있다.
- [x] 음식마다 어떤 모습으로 보일지는 음식 데이터에서 정한다.
- [x] 먹은 음식은 지금처럼 식탁에서 사라지고 클릭되지 않는다.
- [x] 플레이 HUD의 음식 줄이 도형 이름 대신 음식을 가리키는 방식으로 바뀐다(예: 자리 순서).
- [x] 음식 모습에 국기나 계열 표시가 없다.

## 범위 밖
- 2차 음식 15종, 먹는 순간의 효과

## 사전 전제
- task 02-1의 식탁 음식 자리, task 03-1의 음식 데이터

## 구현 결과

- 에셋 출처·라이선스: 외부 에셋을 사용하지 않고 에이전트가 Python 스크립트(`Tools/Data/setup_foods.py`)와 `GeometryScript`·버텍스 컬러(`M_ELB_CowPartColors`)로 1차 음식 27종 전체를 로우폴리 3D 정적 메시로 직접 조형했다. 외부 라이선스 없음.
- 음식 데이터(`ELB_GameTypes.h`, `Data/ELB_Foods.csv` → `Content/Data/DT_Foods`):
  - `FELB_FoodRow`에 `FoodMesh`(`TSoftObjectPtr<UStaticMesh>`) 칸을 추가하고 1차 음식 27종 행마다 전용 3D 정적 메시(`Content/Meshes/SM_ELB_Food_<행이름>`)를 지정했다.
  - 모든 3D 음식 메시는 국기·계열 표시·소고기 재료를 일절 넣지 않았다(GDD 6·7번).
- 제작한 3D 정적 메시(`Content/Meshes/`):
  - `SM_ELB_FoodPlate`: 식탁 기본 자리 표시용 도자기 접시 메시(단순 박스 충돌 포함)
  - `SM_ELB_Food_*`(27종, 각각 그릇·접시·뚝배기·찜기·게다·코스터 등 전용 식기와 음식 입체 형상을 하나로 합친 단일 정적 메시, 클릭용 박스 단순 충돌 포함):
    - 유제품: `Milk`(우유병과 컵), `Yogurt`(베리·스푼 요거트 볼), `IceCream`(와플 콘 4스쿱 아이스크림)
    - 한국·중화: `Bibimbap`(돌솥 오색 나물 비빔밥), `Tteokbokki`(가래떡·어묵·계란 떡볶이), `KimchiStew`(뚝배기 두부 김치찌개), `Jjajangmyeon`(춘장·오이채 짜장면)
    - 일본: `Sushi`(나무 게다 연어·새우·계란 초밥), `Ramen`(돈부리 면·김·반숙란·차슈·나루토마키 라멘), `Onigiri`(김 감싼 삼각 주먹밥 2개와 우메보시), `JapaneseCurry`(반반 밥·당근감자 카레)
    - 미국: `HotDog`(번·소시지·머스터드 핫도그), `FriedChicken`(바삭한 닭다리 3개와 소스), `Pancakes`(3단 메이플 시럽·버터 팬케이크), `CaliforniaRoll`(슬레이트 보드 우라마키 4조각)
    - 영국: `FishAndChips`(생선 튀김·감자튀김·레몬·타르타르), `BlackTea`(찻잔·받침 호박빛 홍차와 레몬·비스킷), `Scone`(크림·딸기잼 스콘 2개)
    - 인도: `Curry`(황동 카라히 그릇 마살라 커리), `Naan`(화덕 물방울 난 2장), `Lassi`(유리잔 망고·요거트 라씨와 빨대)
    - 중국: `Malatang`(청경채·연근·어묵꼬치 마라탕), `DimSum`(대나무 찜기 샤오롱바오 4개), `Guobaorou`(꿔바로우와 당근·파채)
    - 이탈리아: `Pasta`(스파게티 면 둥지와 토마토·바질 파스타), `Risotto`(사프란 버섯 리소토), `Pizza`(나무 보드 마르게리타 피자 2조각)
- 식탁·HUD 동작(`ELB_DiningTable`, `UI/ELB_FoodLabelWidget`, `ELB_GameMode`, `UI/ELB_MealHudWidget`):
  - `BP_Table`의 음식 자리 4개(`FoodSlot1`~`4`)를 2×2 격자(위줄 1·2번, 아래줄 3·4번)로 배치하고, 끼니마다 뽑힌 3D 음식 메시와 클릭을 통과시키는 화면 공간 이름표(`FoodLabel1`~`4`, `1: 음식명`)를 함께 표시한다.
  - 먹은 음식 자리는 3D 메시와 이름표가 함께 숨겨지고 충돌이 꺼져 다시 클릭되지 않는다.
  - 플레이 HUD의 음식 줄은 기존의 도형 이름(`공`, `원뿔`, `원기둥`, `상자`) 대신 식탁 자리 번호(`1: 음식명` ~ `4: 음식명`, 먹은 뒤 `(먹음)` / `(eaten)`)를 표시한다.
- 확인용 콘솔 명령(`ELB.PreviewFoods`, 개발 빌드 전용):
  - `ELB.PreviewFoods 1`, `ELB.PreviewFoods 2`, `ELB.PreviewFoods 3`: 1차 음식 27종 3D 모델을 9개씩 3페이지 3/4 시점 전시장으로 크게 보여 준다.
  - `ELB.PreviewFoods Table [시작번호]`: 원룸 식탁 위에 지정한 번호부터 4개 3D 음식을 바로 차려 보여 준다.
  - `ELB.PreviewFoods Off`: 미리보기를 끄고 원룸 고정 카메라로 돌아간다.
- 자동 테스트(`Tests/ELB_FoodPresentationTest.cpp`): `EatLyingBeingCow.FoodPresentation.AllPrimaryFoods` 추가(27종 3D 메시 로드·삼각형·단순 충돌·고유성 및 식탁 서빙/제거 검증, 총 14개 테스트).

## 수동 작업

없음. 27종 3D 정적 메시 생성, 이전 2D 카드 에셋 정리, `BP_Table`·`DT_Foods` 반영은 모두 스크립트(`Tools/Data/setup_foods.py --apply`, `Tools/Data/import_data_tables.py --apply`)로 적용해 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터를 실행하고 `Session Frontend`에서 `EatLyingBeingCow` 자동화 테스트 14개(`FoodPresentation.AllPrimaryFoods` 포함)가 모두 통과하는지 확인한다.
  - (참고) 2026-11-29 Editor 정식 빌드 성공, `setup_foods.py --apply` 및 `import_data_tables.py --apply` 적용 완료, 명령줄 자동화 테스트 14개 모두 통과.
- [x] 2. `L_Room`에서 PIE를 시작하고 콘솔에 `ELB.PreviewFoods 1`, `ELB.PreviewFoods 2`, `ELB.PreviewFoods 3`을 차례로 입력해 1차 음식 27종이 모두 서로 구분되는 3D 음식 메시와 이름표로 보이며 국기나 계열 표시가 없는지 확인한 뒤, `ELB.PreviewFoods Off`로 닫는다.
  - (참고) 2026-11-29 `-game`에서 1~9번(`ScreenShot00021.png`), 10~18번(`ScreenShot00022.png`), 19~27번(`ScreenShot00023.png`) 엔진 스크린샷으로 27종 3D 메시 외형과 국기·계열 표시 없음을 확인했다.
- [x] 3. 게임을 시작(또는 `ELB.QuickStart`)해 식탁 위에 음식 4개가 2×2 3D 음식 메시+이름표(`1`~`4`번)로 놓이고, 왼쪽 위 플레이 HUD의 음식 줄도 도형 이름 대신 `1`~`4`번 자리 순서로 표시되는지 확인한다. 이어서 식탁의 음식을 클릭해 먹으면 그 자리의 3D 음식과 이름표가 식탁에서 사라지고 다시 클릭되지 않으며 HUD에 `(먹음)`으로 바뀌는지 확인한다.
  - (참고) 2026-11-29 `-game`에서 1일차 아침 식탁 3D 음식 서빙·HUD 표시(`ScreenShot00024.png`), 카메라 가시성 단순 충돌 광선 검사(4개 3D 메시 모두 적중), 1번 음식 섭취 후 식탁 제거 및 HUD `(먹음)` 반영(`ScreenShot00025.png`)을 확인했다. 확인 후 `Saved/SaveGames` 임시 저장 파일을 삭제했다.
