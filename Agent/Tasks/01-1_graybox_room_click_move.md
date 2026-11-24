# Task 01-1 - 회색 박스 원룸과 클릭 이동

- 담당 에이전트: Claude
- 확인 모드: 수동 실행 확인
- 네트워크 영향: 해당 없음

## 설명
게임을 시작하면 회색 박스로 만든 원룸이 고정된 3인칭 시점으로 보이고, 플레이어가 마우스 왼쪽 클릭만으로 식탁, 침대, 소파까지 캐릭터를 걸어가게 할 수 있는 상태를 만든다. 이후 먹기와 눕기 기능을 올릴 수 있는 가장 작은 플레이 공간을 확인하는 단계다.

## 구현 항목
- [x] 플레이를 시작하면 이 게임의 원룸 맵이 열린다.
- [x] 원룸에 바닥과 벽이 있고, 식탁, 침대, 소파가 서로 구분되는 회색 박스 형태로 놓여 있다.
- [x] 원룸 전체를 비스듬히 내려다보는 고정 카메라로 화면이 보이고, 플레이 중 카메라가 움직이지 않는다.
- [x] 임시 외형의 플레이어 캐릭터가 원룸 안에 나타난다.
- [x] 플레이 중 마우스 커서가 보이고, 조작은 마우스 왼쪽 클릭만 사용한다.
- [x] 식탁, 침대, 소파를 클릭하면 캐릭터가 해당 오브젝트마다 정해진 도착 지점까지 자동으로 걸어가서 멈춘다.
- [x] 이동 중 다른 오브젝트를 클릭하면 새로 클릭한 오브젝트로 목적지가 바뀐다.
- [x] 식탁, 침대, 소파가 아닌 곳을 클릭하면 캐릭터가 반응하지 않는다.
- [x] 캐릭터가 벽과 가구를 통과하지 않고 도착 지점까지 갈 수 있다.

## 범위 밖
- 음식 표시와 먹기, 눕기, 식후 타이머, 배율, 끼니 진행
- 판정, 프로필, 목표 소 선택, 결과 화면, 저장, 현지화
- UI와 사운드
- 최종 캐릭터, 가구, 원룸 아트와 애니메이션
- 소 부위 표시와 변신 연출

## 구현 결과

- C++ 클래스: `AELB_PlayerController`(커서, 클릭, 이동 명령), `AELB_RoomObject`(가구 공통 부모, 도착 지점)
- 모듈 의존성: `AIModule`, `NavigationSystem` 추가
- 고정 카메라는 코드 없이 맵의 Camera Actor의 `Auto Activate for Player`로 동작
- 아래 에셋을 만들기 전에는 게임에서 동작을 확인할 수 없음
- 클릭이 무시되거나 이동이 실패하면 `ELB_PlayerController`가 Output Log(`LogTemp`)에 이유를 남긴다: 가구가 아닌 대상, 길찾기 데이터 없음, 조종 캐릭터 없음, 출발점·도착점이 길찾기 영역 밖
- 수동 작업 중 확인된 문제와 해결
  - 가구 BP의 `Arrival Point` Location을 비워 두면 도착점이 가구 안이라 이동하지 않음 → BP에서 값 지정
  - 방이 원점에 걸쳐 NavMesh 타일 4칸이 필요한데 일부 칸이 생성되지 않음 → `Navigation Mesh`의 `Fixed Tile Pool Size` 켬(`Tile Pool Size` 1024), `Runtime Generation` `Dynamic`

## 필요 에셋 목록

모두 임시 에셋이며 사용자가 에디터에서 만듭니다. 메시는 엔진 기본 `Cube`만 사용하므로 외부 에셋은 필요 없습니다.

| 폴더 | 에셋 이름 | 종류 | 부모 클래스 | 역할 |
| --- | --- | --- | --- | --- |
| `Content/Input` | `IA_Click` | Input Action | - | 클릭 입력 |
| `Content/Input` | `IMC_Default` | Input Mapping Context | - | 마우스 왼쪽 버튼을 `IA_Click`에 연결 |
| `Content/Blueprints` | `BP_ELB_PlayerController` | Blueprint Class | `ELB_PlayerController` | 입력 에셋 지정 |
| `Content/Blueprints` | `BP_ELB_PlayerCharacter` | Blueprint Class | `Character` | 임시 큐브 외형의 캐릭터 |
| `Content/Blueprints` | `BP_ELB_GameMode` | Blueprint Class | `Game Mode Base` | 캐릭터와 컨트롤러 지정 |
| `Content/Blueprints` | `BP_Table` | Blueprint Class | `ELB_RoomObject` | 식탁 |
| `Content/Blueprints` | `BP_Bed` | Blueprint Class | `ELB_RoomObject` | 침대 |
| `Content/Blueprints` | `BP_Sofa` | Blueprint Class | `ELB_RoomObject` | 소파 |
| `Content/Maps` | `L_Room` | Level | - | 원룸 맵 |

`L_Room`에 배치할 액터

| 액터 | 개수 | 역할 |
| --- | --- | --- |
| Cube | 5 | 바닥 1, 벽 4 |
| `BP_Table`, `BP_Bed`, `BP_Sofa` | 각 1 | 클릭할 가구 |
| Player Start | 1 | 캐릭터 시작 위치 |
| Camera Actor | 1 | 고정 카메라 |
| Nav Mesh Bounds Volume | 1 | 캐릭터 길찾기 범위 |

## 수동 작업

먼저 아래 `결과 확인`의 1번(정식 빌드)을 끝내야 `ELB_` 부모 클래스가 에디터에 나타납니다.

### 1. 폴더 만들기

- [x] Content Browser의 `Content`에 `Input`, `Blueprints`, `Maps` 폴더를 만든다.

### 2. 입력 에셋

- [x] `Content/Input`에서 우클릭 → `Input` → `Input Action`으로 `IA_Click`을 만든다. `Value Type`은 기본값 `Digital (bool)`로 둔다.
- [x] 같은 곳에서 우클릭 → `Input` → `Input Mapping Context`로 `IMC_Default`를 만든다.
- [x] `IMC_Default`를 열고 `Mappings`의 `+`를 눌러 `IA_Click`을 고른 뒤, 키를 `Left Mouse Button`으로 지정하고 저장한다.

### 3. Blueprint

`Content/Blueprints`에서 우클릭 → `Blueprint Class` → `All Classes`에서 부모를 검색해 만듭니다.

- [x] `BP_ELB_PlayerController` (부모 `ELB_PlayerController`): `Class Defaults`의 `Click Mapping Context`에 `IMC_Default`, `Click Action`에 `IA_Click`을 지정한다.
- [x] `BP_ELB_PlayerCharacter` (부모 `Character`)
  - `Capsule Component` 아래에 `Cube`를 추가하고 Scale을 `(0.6, 0.6, 1.76)`, `Collision Presets`를 `NoCollision`으로 둔다. (`Components`에서 `Cube` 선택 → `Details`의 `Collision` 항목 → `Collision Presets` 드롭다운)
  - `Class Defaults`에서 `Use Controller Rotation Yaw`를 끈다.
  - `Character Movement`에서 `Orient Rotation to Movement`를 켠다.
- [x] `BP_ELB_GameMode` (부모 `Game Mode Base`): `Default Pawn Class`를 `BP_ELB_PlayerCharacter`, `Player Controller Class`를 `BP_ELB_PlayerController`로 지정한다.
- [x] 가구 3종 (부모 `ELB_RoomObject`): Blueprint 편집기의 `Components`에서 `Mesh`를 선택하고 `Details`의 `Static Mesh`를 `/Engine/BasicShapes/Cube`로 지정한 뒤 아래 값을 넣는다. 빠뜨리면 Build Paths 때 `Static mesh actor has NULL StaticMesh property` 경고가 나온다. `ArrivalPoint`는 캐릭터가 멈출 위치이며, `Components`에서 `Arrival Point`를 따로 선택해 Location을 넣는다. 기본값 `(0, 0, 0)`으로 두면 도착점이 가구 안이라 캐릭터가 움직이지 않는다.

| Blueprint | `Mesh` Location | `Mesh` Scale | `ArrivalPoint` Location |
| --- | --- | --- | --- |
| `BP_Table` | `(0, 0, 37.5)` | `(1.5, 1, 0.75)` | `(0, -110, 0)` |
| `BP_Bed` | `(0, 0, 25)` | `(2, 1.4, 0.5)` | `(0, -130, 0)` |
| `BP_Sofa` | `(0, 0, 30)` | `(1.8, 0.8, 0.6)` | `(0, -100, 0)` |

### 4. 맵 `L_Room`

- [x] `File` → `New Level` → `Basic`을 고르고 `Content/Maps/L_Room`으로 저장한다.
- [x] 기본으로 들어 있는 바닥(`Floor`)을 삭제한다. 조명과 하늘은 그대로 둔다.
- [x] `Place Actors`의 `Cube`를 5개 놓고 아래 값을 넣는다.

| 이름 | Location | Scale |
| --- | --- | --- |
| Floor | `(0, 0, -10)` | `(8.4, 8.4, 0.2)` |
| Wall_North | `(410, 0, 75)` | `(0.2, 8.4, 1.5)` |
| Wall_South | `(-410, 0, 75)` | `(0.2, 8.4, 1.5)` |
| Wall_East | `(0, 410, 75)` | `(8.4, 0.2, 1.5)` |
| Wall_West | `(0, -410, 75)` | `(8.4, 0.2, 1.5)` |

- [x] 가구를 끌어다 놓고 Location을 지정한다: `BP_Table (0, 100, 0)`, `BP_Bed (250, 250, 0)`, `BP_Sofa (-250, 250, 0)`
- [x] `Player Start`를 `(0, -250, 100)`에 둔다. 이미 있으면 그것을 옮긴다.
- [x] `Camera Actor`를 놓고 Location `(-750, -750, 800)`, Rotation `(X 0, Y -37, Z 45)`, `Auto Activate for Player`를 `Player 0`으로 지정한다.
- [x] `Place Actors` → `Volumes` → `Nav Mesh Bounds Volume`을 놓고 Location `(0, 0, 50)`, Scale `(4.5, 4.5, 1.5)`로 지정한다.
- [x] 맨 위 메뉴 막대의 `Build` → `Navigation` 구역의 `Build Paths`를 실행한다. 뷰포트에서 `P`를 눌러 바닥이 초록색이면 된다.
- [x] `File` → `Save All`로 저장한다.

### 5. 프로젝트 설정

- [x] `Edit` → `Project Settings` → `Maps & Modes`에서 `Default GameMode`를 `BP_ELB_GameMode`로 지정한다.
- [x] 같은 화면에서 `Editor Startup Map`과 `Game Default Map`을 `L_Room`으로 지정한다.
- [x] `Navigation Mesh`에서 `Runtime Generation`을 `Dynamic`, `Fixed Tile Pool Size`를 켬(`Tile Pool Size` 1024)으로 지정한다. 빠뜨리면 바닥 일부에 길찾기 영역이 생기지 않는다.

## 완료 조건

### 에이전트 확인
- [x] 관련 코드 수정 완료
- [x] 로컬 정적 점검 또는 프로젝트 구조 기준 확인 완료
- [x] Unreal C++/Blueprint/에셋 규칙 위반 없음
- [x] 현재 task 문서가 실제 구현 기준으로 갱신됨

### 결과 확인
- [x] 1. 에디터 종료 → 정식 빌드 → 에디터 실행 (수동 작업보다 먼저 진행)
  - 에디터를 닫고 `Eat_Lying_BeingCow.uproject`를 우클릭해 `Generate Visual Studio project files`를 실행한다. Windows 11에서는 `추가 옵션 표시` 안에 있다.
  - `Eat_Lying_BeingCow.sln`을 열고 상단을 `Development Editor`, `Win64`로 둔다.
  - `Games/Eat_Lying_BeingCow` 프로젝트를 우클릭해 `Build`를 실행하고 오류 0개인지 확인한다.
  - `.uproject`로 에디터를 열고, `All Classes` 검색에 `ELB_PlayerController`와 `ELB_RoomObject`가 나오는지 확인한다.
- [x] 2. `L_Room`에서 `P` 키를 눌렀을 때 바닥이 초록색으로 표시되고, 가구 자리는 비어 있으며, 가구 앞의 화살표가 초록색 위에 있다. 확인 후 `P`로 끈다.
- [x] 3. PIE를 실행하면 방 전체가 비스듬히 보이고, 카메라가 움직이지 않으며, 마우스 커서가 보인다.
- [x] 4. 큐브 모양 캐릭터가 방 안에 나타난다.
- [x] 5. 식탁, 침대, 소파를 각각 클릭하면 캐릭터가 그 가구 앞까지 걸어가서 멈춘다.
- [x] 6. 이동 중에 다른 가구를 클릭하면 바로 그쪽으로 방향을 바꾼다.
- [x] 7. 바닥이나 벽을 클릭하면 캐릭터가 반응하지 않는다.
- [x] 8. 이동하는 동안 캐릭터가 벽과 가구를 통과하지 않는다.
- [x] 9. PIE를 끄고 에디터를 다시 열어도 `L_Room`이 시작 맵으로 열린다.
