# Task 09-2 - 원룸 소품과 시간대 조명

- 담당 에이전트: Gemini
- 확인 모드: 에이전트 참고 확인 허용
- 네트워크 영향: 해당 없음

## 설명
회색 박스 원룸의 식탁, 침대, 소파, 창문을 로우폴리 소품으로 바꾸고, 끼니마다 아침·점심·저녁, 3일차 마지막에는 밤으로 조명이 바뀌게 한다. 조명 변화는 GDD 11번에서 시간이 부족하면 UI 텍스트로 대체할 수 있는 항목이다.

## 구현 항목
- [x] 식탁, 침대, 소파, 창문이 로우폴리 소품으로 보인다. 출처와 라이선스가 기록되어 있다.
- [x] 소품을 바꿔도 클릭 이동, 도착 지점, 먹기·눕기, 길찾기 영역이 지금처럼 동작한다.
- [x] 끼니가 바뀔 때 조명이 아침·점심·저녁으로 바뀌고, 9끼가 끝나면 밤이 된다.

## 범위 밖
- 원룸 배치 변경, 새 가구 추가

## 사전 전제
- task 01-1의 원룸과 가구 Blueprint

## 구현 결과

- 에셋 출처·라이선스: 외부 에셋을 쓰지 않고 에이전트가 에디터 Python 스크립트(`Tools/Data/setup_room_props.py`)와 `GeometryScript`·버텍스 컬러(`M_ELB_CowPartColors`)로 4종 로우폴리 소품 정적 메시를 직접 조형했다. 외부 라이선스 없음.
- 제작한 로우폴리 소품 정적 메시(`Content/Meshes/`):
  - `SM_ELB_Table`: 원목 상판(윗면 높이 `Z=75.0` 유지)·테두리 몰딩·중앙 패브릭 러너·에이프런·4개 테이퍼 다리 식탁. `150×100×75` 단일 정렬 박스 단순 충돌로 클릭 판정과 NavMesh 장애물 영역을 기존 회색 박스와 똑같이 유지했다.
  - `SM_ELB_Bed`: 원목 침대 프레임·슬랫 헤드보드(`+X`)·베개 2개·매트리스·하늘색 퀼팅 이불·접힌 흰 시트 단 침대(`200×140×50` 박스 단순 충돌).
  - `SM_ELB_Sofa`: 세이지 그린 3인용 패브릭 좌석 쿠션·등받이(`+Y`)·둥근 팔걸이·포인트 쿠션·원목 다리 소파(`180×80×60` 박스 단순 충돌).
  - `SM_ELB_Window`: 원목 창틀·돌출 창턱·하늘빛 유리창과 2×2 창살·커튼봉·양쪽 걷어 묶은 패브릭 커튼 창문.
- 가구 Blueprint 및 `L_Room` 연결(`Tools/Data/setup_room_props.py --apply`):
  - `BP_Table`·`BP_Bed`·`BP_Sofa`의 `Mesh`를 각각 `SM_ELB_Table`·`SM_ELB_Bed`·`SM_ELB_Sofa`로 교체하고 `ArrivalPoint`는 그대로 두었으며, 매트리스·좌석 높이에 맞춰 `BP_Bed`(`(-4, 0, 49)`)와 `BP_Sofa`(`(-4, -8, 42)`)의 `LiePoint`를 조정했다.
  - `L_Room`의 북쪽 벽 안쪽 면(`(399, -90, 90)`)에 `Window`(`StaticMeshActor`, `SM_ELB_Window`)를 배치하고 `DirectionalLight`·`SkyLight` 가동성을 `Movable`로 맞췄다.
- 끼니별 시간대 조명(`ELB_RoomLightingComponent.h/.cpp`, `ELB_GameMode`에 `RoomLightingComponent` 부착):
  - `EELB_TimeOfDay`(`Morning`, `Noon`, `Evening`, `Night`)와 `FELB_LightingPreset`으로 맵의 `DirectionalLight` 각도·밝기·색, `SkyLight` 밝기·색(`RecaptureSky`), `ExponentialHeightFog` 색을 전환한다.
  - 판 시작 전과 1·4·7끼(`아침`)는 따뜻한 아침 햇살(`Morning`), 2·5·8끼(`점심`)는 밝은 정오 햇살(`Noon`), 3·6·9끼(`저녁`)는 붉은 노을(`Evening`), 9끼 종료 시(`OnRunFinished`)는 푸른 달빛 밤(`Night`)이 자동 적용된다.
- 확인용 콘솔 명령(`ELB.PreviewTime`, 개발 빌드 전용):
  - `ELB.PreviewTime Morning | Noon | Evening | Night`: 끼니를 진행하지 않고 즉시 해당 시간대 조명을 적용한다.
- 자동 테스트(`Tests/ELB_RoomPropsLightingTest.cpp`): `EatLyingBeingCow.RoomProps.FurnitureAndLighting` 추가(소품 메시 4종 로드·삼각형·충돌, `BP_Table`·`BP_Bed`·`BP_Sofa` 메시 연결·도착 지점·눕기 가능 여부, 1→2→3→4끼 및 9끼 종료 시 시간대 조명 전환 검증, 총 16개 테스트).

## 수동 작업

없음. 소품 메시 4종 제작과 `BP_Table`·`BP_Bed`·`BP_Sofa`·`L_Room` 적용은 `Tools/Data/setup_room_props.py --apply`로 저장했다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행 후 `Session Frontend`에서 `EatLyingBeingCow` 자동화 테스트 16개(`RoomProps.FurnitureAndLighting` 포함)가 모두 통과하는지 확인한다.
  - (참고) 2026-11-29 Editor 정식 빌드 성공, `setup_room_props.py --apply` 적용 완료, 명령줄 자동화 테스트 16개 모두 통과.
- [x] 2. `L_Room`을 열어 식탁, 침대, 소파, 창문이 회색 박스 대신 로우폴리 소품으로 보이고, PIE에서 식탁·침대·소파를 클릭해 이동·먹기·침대/소파 눕기가 기존처럼 자연스럽게 동작하는지 확인한다.
  - (참고) 2026-11-29 `-game`에서 카메라 가시성 광선 검사(`BP_Table`, `BP_Bed`, `BP_Sofa` 모두 적중), 4종 로우폴리 소품 외형(`ScreenShot00028.png`), 음식 섭취 후 길찾기 이동 및 새 침대에 눕기(`ScreenShot00029.png`), 새 소파에 눕기(`ScreenShot00031.png`)를 확인했다.
- [x] 3. 끼니가 진행될 때 조명이 아침(1끼) → 점심(2끼) → 저녁(3끼)으로 바뀌고 9끼 종료(또는 `ELB.PreviewTime Night`) 시 밤 분위기가 되는지 확인한다(빠른 확인: 콘솔 `ELB.PreviewTime Morning|Noon|Evening|Night`).
  - (참고) 2026-11-29 `-game`에서 1끼 아침(`ScreenShot00028.png`), 2끼 점심(`ScreenShot00030.png`), 3끼 저녁 노을(`ScreenShot00032.png`), 밤 달빛(`ScreenShot00033.png`) 조명 전환을 엔진 스크린샷으로 확인했다. 확인 후 `Saved/SaveGames` 임시 저장 파일을 삭제했다.
