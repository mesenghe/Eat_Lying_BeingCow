# Task 08-1 - 결과 소 외형 8종

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
GDD 9번 계획대로 기본 소 메시 1개에 색·무늬 머티리얼과 품종 파츠를 조합해 1차 소 8종의 외형을 만든다. 외형은 소 데이터에서 정해지며, 결과 소를 보여 줄 수 있는 표시용 액터를 만든다.

## 구현 항목
- [x] 기본 소 메시가 있고 출처와 라이선스가 기록되어 있다.
- [x] 1차 소 8종이 GDD 8번 `외형 특징`대로 구분된다(흑백 얼룩, 황갈색, 검은 털과 마블링, 어깨 혹과 갈색 털, 긴 주황 털과 넓은 뿔, 등 혹과 처진 귀, 짙은 회색과 휜 뿔, 거대한 흰 몸).
- [x] 각 소의 외형(머티리얼, 품종 파츠)은 소 데이터에서 바꿀 수 있다.
- [x] 계열을 넘겨 주면 그 소의 외형으로 보이는 표시용 소가 있다.
- [x] 확인용으로 8종을 차례로 볼 수 있다.

## 범위 밖
- 변신 연출(08-2), 잡종소·황금소 외형(08-3), 2차 소 5종

## 사전 전제
- task 03-1의 소 데이터

## 구현 결과

- 에셋 출처: 사용자 결정(2026-11-28 "에셋도 너가 만들어")에 따라 외부 모델·텍스처·라이선스를 쓰지 않고 에이전트가 Geometry Script와 절차적 텍스처로 직접 제작했다. 외부 라이선스 없음.
- 소 외형 데이터(`ELB_GameTypes.h`의 `FELB_CowRow`, `Data/ELB_Cows.csv` → `Content/Data/DT_Cows`):
  - `CoatMaterial`(`TSoftObjectPtr<UMaterialInterface>`): 기본 소 메시와 털 계열 파츠에 입히는 색·무늬 머티리얼
  - `PartMeshes`(`TArray<TSoftObjectPtr<UStaticMesh>>`): 기본 소 메시에 추가로 붙이는 품종 파츠 메시 목록
  - `BodyScale`(`float`): 발바닥(`Z=0`) 기준 소 전체 크기 배율(키아니나 `1.28`, 물소 `1.05`, 아메리칸 버팔로 `1.08`, 나머지 `1.0`)
- 제작한 메시·머티리얼 에셋:
  - 기본 소·세부 메시(`Content/Meshes/`): `SM_ELB_CowBase`(몸통·다리·목·머리·꼬리), `SM_ELB_CowDetails`(분홍 주둥이·콧구멍·눈·발굽, `M_ELB_CowPartColors` 사용)
  - 품종 파츠 12종(`Content/Meshes/`): `SM_ELB_Breed_EarsStandard`, `SM_ELB_Breed_EarsDroopy`(처진 큰 귀), `SM_ELB_Breed_HornsShort`, `SM_ELB_Breed_HornsShortDark`, `SM_ELB_Breed_HornsWide`(넓은 뿔), `SM_ELB_Breed_HornsCurvedBack`(뒤로 휜 큰 뿔), `SM_ELB_Breed_HumpShoulder`(어깨 혹), `SM_ELB_Breed_ShaggyMane`(덥수룩한 갈색 털), `SM_ELB_Breed_HumpBack`(등 혹), `SM_ELB_Breed_LongCoat`(긴 털), `SM_ELB_Breed_Forelock`(앞머리), `SM_ELB_Breed_Udder`(젖통)
  - 머티리얼·무늬(`Content/Materials/`): 기준 머티리얼 `M_ELB_CowCoat`, 무늬 텍스처 `T_ELB_Pattern_Holstein`(흑백 얼룩)·`T_ELB_Pattern_Wagyu`(마블링 결), 품종별 인스턴스 8종(`MI_ELB_Coat_Holstein`, `MI_ELB_Coat_Hanwoo`, `MI_ELB_Coat_Wagyu`, `MI_ELB_Coat_AmericanBuffalo`, `MI_ELB_Coat_Highland`, `MI_ELB_Coat_Gir`, `MI_ELB_Coat_WaterBuffalo`, `MI_ELB_Coat_Chianina`)
- 표시용 소 액터(`ELB_DisplayCow.h/.cpp` → `Content/Blueprints/BP_ELB_DisplayCow`, `BP_ELB_GameMode`의 `DisplayCowClass`에 연결):
  - `SetCowCategory(EELB_CowCategory)` 또는 에디터 Details의 `Category` 변경으로 해당 소 행의 머티리얼·품종 파츠·크기 배율을 즉시 적용한다.
- 확인용 콘솔 명령(`ELB.PreviewCow`, `#if !UE_BUILD_SHIPPING` 개발 빌드 전용, 왼쪽 위 안내 위젯 `ELB_PreviewBannerWidget` 함께 표시):
  - `ELB.PreviewCow` (또는 `ELB.PreviewCow Next`): 원룸에 표시용 소를 띄워 가까이 비추고 호출할 때마다 1~8번 소(`Dairy` → `Italy`)를 차례로 넘긴다.
  - `ELB.PreviewCow All [초]`: 8종을 지정한 간격(기본 `1.5`초)으로 자동 순회한다.
  - `ELB.PreviewCow <Dairy~Italy 또는 1~8>`: 해당 소를 바로 보여 준다.
  - `ELB.PreviewCow Off`: 미리보기 소를 지우고 원래 카메라·캐릭터·화면을 복구한다.
- 자동 테스트(`Tests/ELB_CowAppearanceTest.cpp`): `EatLyingBeingCow.CowAppearance.AllPrimaryCows`에서 8종 행·머티리얼·파츠 로드, 외형 조합 고유성, 키아니나 크기 배율을 검증한다.
- 에셋 생성 스크립트(`Tools/Data/setup_result_cows.py`): 기본 실행은 미리보기이며, 에디터 종료 후 `UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<스크립트 경로> --apply" -unattended -nosplash -nullrhi`와 `Tools/Data/import_data_tables.py --apply`로 재적용할 수 있다.

## 수동 작업

없음. 메시·머티리얼·Blueprint·데이터 테이블은 에이전트가 스크립트로 생성해 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행. `Content/Data/DT_Cows`를 열면 1차 소 8종 행마다 `Coat Material`, `Part Meshes`, `Body Scale`이 채워져 있고, `Content/Blueprints/BP_ELB_DisplayCow` 뷰포트에서 Details의 `Category`를 바꾸면 해당 소 외형으로 바뀐다.
  - (참고) 2026-11-28 Editor 정식 빌드 성공, `setup_result_cows.py --apply` 및 `import_data_tables.py --apply` 적용 완료. `EatLyingBeingCow` 자동화 테스트 12개(`AllPrimaryCows` 포함) 모두 통과.
- [x] 2. `L_Room`에서 PIE를 시작하고 콘솔에 `ELB.PreviewCow All`(또는 `ELB.PreviewCow` 반복 입력)을 실행해 1차 소 8종이 차례로 나오며 외형 특징(홀스타인 흑백 얼룩, 한우 황갈색, 와규 검은 털과 마블링, 아메리칸 버팔로 어깨 혹과 갈색 털, 하이랜드 긴 주황 털·앞머리·넓은 뿔, 기르 등 혹과 처진 귀, 물소 짙은 회색과 뒤로 휜 뿔, 키아니나 거대한 흰 몸)이 구분되는지 확인한다. `ELB.PreviewCow Off`를 입력하면 원래 화면으로 돌아온다.
  - (참고) 2026-11-28 `-game` 실행에서 `ELB.PreviewCow`로 1~8번 소를 차례로 호출해 엔진 스크린샷 8장(`ScreenShot00003.png`~`ScreenShot00010.png`)으로 8종 외형 특징과 한글 배너 표시를 모두 확인했고, `ELB.PreviewCow Off` 후 표시용 소 제거를 확인했다. 확인 후 `Saved/SaveGames`에 부산물 저장 파일이 없음을 확인했다.
