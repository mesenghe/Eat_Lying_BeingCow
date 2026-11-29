# Task 08-3 - 잡종소와 황금소 외형

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
GDD 8번 `특수 결과`의 잡종소(두 소의 외형을 반반)와 황금소(히든) 외형을 만들고 변신 연출에 연결한다. GDD 11번의 "시간이 있으면 구현" 항목이다.

## 구현 항목
- [x] 잡종소는 1위와 2위 계열 소의 외형이 반반 섞여 보인다.
- [x] 황금소는 1위 계열 소의 모양에 황금빛 외형으로 보인다.
- [x] 변신 연출(08-2)에서 잡종소·황금소 결과일 때 이 외형이 나타난다.

## 범위 밖
- 황금소 전용 특수 효과·음악

## 사전 전제
- task 05-2의 판정, task 08-1·08-2의 외형과 연출

## 구현 결과

- 에셋 출처: 외부 에셋을 쓰지 않고 에이전트가 머티리얼 그래프(`Tools/Data/setup_hybrid_golden.py`)로 직접 제작했다. 외부 라이선스 없음.
- 제작한 머티리얼(`Content/Materials/` → `BP_ELB_DisplayCow` 기본값에 연결):
  - `M_ELB_GoldenCow`: 금속성(`Metallic 0.88`, `Roughness 0.24`)과 은은한 자체 발광을 가진 황금빛 머티리얼
  - `M_ELB_HybridCoat`: 액터 중심 우측 축(`SplitAxis`) 기준 부호 거리로 왼쪽 반(`Y<=0`)에는 1위 소의 색·무늬(`CoatColorA`·`CoatTextureA`), 오른쪽 반(`Y>0`)에는 2위 소의 색·무늬(`CoatColorB`·`CoatTextureB`)를 픽셀 단위로 나눠 입히는 반반 몸통 머티리얼
  - `M_ELB_HybridSideCoat`, `M_ELB_HybridSideVertex`: 양면 마스크(`BLEND_MASKED`)로 1위 소의 품종 파츠는 왼쪽 절반만, 2위 소의 품종 파츠는 오른쪽 절반만 남기는 반쪽 파츠 머티리얼(어느 두 계열 조합이든 56가지 조합 모두 반반 파츠·무늬로 표현)
- 표시용 소·변신 연출 연동:
  - `ELB_DisplayCow`: `SetHybridCategories(Primary, Secondary)`(두 소의 평균 크기 배율 + 반반 몸통 + 양쪽 반쪽 파츠 결합)와 `SetGoldenCategory(Target)`(1위 계열 소의 몸통·품종 파츠 전체에 `M_ELB_GoldenCow` 적용) 추가.
  - `ELB_TransformComponent`: 3일차 밤 변신 순간 판정 결과가 `Hybrid`면 `SetHybridCategories(TopCategory, SecondCategory)`(반반이 잘 보이도록 정면 가까이 회전), `Golden`이면 `SetGoldenCategory(TopCategory)`와 따뜻한 금빛 조명을 적용.
  - 확인용 콘솔 명령 확장(`ELB.TestTransform`, 개발 빌드 전용):
    - `ELB.TestTransform Hybrid [1위계열] [2위계열]` (예: `ELB.TestTransform Hybrid Dairy UK`, `ELB.TestTransform Hybrid Japan India`)
    - `ELB.TestTransform Golden [1위계열]` (예: `ELB.TestTransform Golden Korea`, `ELB.TestTransform Golden UK`)
- 자동 테스트(`Tests/ELB_CowAppearanceTest.cpp`): `EatLyingBeingCow.CowAppearance.HybridAndGolden` 추가(총 13개 테스트).
- 에셋 설정 스크립트(`Tools/Data/setup_hybrid_golden.py`): 기본 실행은 미리보기이며, 에디터 종료 후 `UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<스크립트 경로> --apply" -unattended -nosplash -nullrhi`로 재적용할 수 있다.

## 수동 작업

없음. 머티리얼 생성과 `BP_ELB_DisplayCow` 기본값 연결은 스크립트로 적용해 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행. `Session Frontend`에서 `EatLyingBeingCow` 자동화 테스트 13개(`HybridAndGolden` 포함)가 모두 통과한다.
  - (참고) 2026-11-29 Editor 정식 빌드 성공, `setup_hybrid_golden.py --apply` 적용 완료, 명령줄 자동화 테스트 13개 모두 통과.
- [x] 2. `L_Room`에서 PIE를 시작하고 콘솔에 `ELB.TestTransform Hybrid Dairy UK` 및 `ELB.TestTransform Hybrid Japan India`를 입력해, 3일차 밤 변신 연출에서 두 소의 색·무늬와 품종 파츠(넓은 뿔·긴 털, 등 혹·처진 귀 등)가 좌우 반반 섞여 나타나고 잡종소 결과 카드로 이어지는지 확인한다.
  - (참고) 2026-11-29 `-game`에서 홀스타인×하이랜드(`ScreenShot00019.png`)와 와규×기르(`ScreenShot00020.png`) 좌우 반반 외형 및 잡종소 결과 카드 전환을 확인했다.
- [x] 3. 콘솔에 `ELB.TestTransform Golden UK`(또는 소띠 조건 `ELB.AutoPlay Korea 1985-05-01 Solar Female`로 9끼 진행)를 입력해, 1위 계열 소의 모양과 품종 파츠를 유지한 채 황금빛 외형으로 변신하고 황금소 결과 카드로 이어지는지 확인한다.
  - (참고) 2026-11-29 `-game`에서 9끼 소띠 자동 진행 황금 한우(`ScreenShot00016.png`)와 `ELB.TestTransform Golden UK` 황금 하이랜드(`ScreenShot00017.png`) 변신 연출을 확인했다. 확인 후 `Saved/SaveGames` 임시 저장 파일을 삭제했다.
