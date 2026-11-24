# 🎬 언리얼 엔진 레벨 시퀀스(Level Sequence) 보스 조우 컷신 제작 가이드

> **참고 예시 문서입니다.** 이전 프로젝트(CodexYahoo)에서 쓴 가이드를 그대로 보관했습니다. 문서 속 `BP_Char_B`, `BP_Char_D`, `ADM_MechBossCharacter`, 애니메이션 이름과 코드 링크는 그 프로젝트 기준이며 새 프로젝트에는 없습니다. 시퀀서 조작 절차(STEP 1~5)만 참고하고, 이름은 새 프로젝트의 실제 에셋으로 바꿔 읽으세요.

이 문서는 주인공(`BP_Char_B`, 홀란드)이 보스(`BP_Char_D`, 메카 보스) 근처로 다가갔을 때 실행되는 **조우 컷신(Encounter Cutscene)**을 언리얼 엔진의 **레벨 시퀀스(Level Sequence)**로 직접 꾸미고 수정하는 방법을 단계별로 설명합니다.

---

## 💡 시작하기 전에: 현재 C++ 코드가 자동으로 해주는 일

이미 [`ADM_MechBossCharacter`](file:///d:/UE_Project/CodexYahoo_New/Source/CodexYaho_UE_Project/DM_MechBossCharacter.h) (`BP_Char_D`)에 다음 기능이 구현되어 있습니다:
1. 주인공이 보스 반경 `EncounterTriggerDistance`(기본 `2200.0`) 안으로 들어오면 **자동으로 컷신 모드가 켜집니다.**
2. 컷신이 시작되면 **플레이어 이동/시선/공격 입력 잠금**, **주변 일반 몬스터 AI 일시 정지**, **HUD 숨김**이 자동으로 처리됩니다.
3. 보스의 `Encounter Level Sequence` 슬롯에 레벨 시퀀스 에셋을 넣어두면, **코드가 해당 시퀀스를 자동 재생**하고 **재생이 끝나는 순간 자동으로 카메라와 조작을 원래대로 복구한 뒤 보스전을 시작**합니다.

따라서 복잡한 블루프린트 코딩 없이 **시퀀서(Sequencer)에서 애니메이션과 카메라 연출만 배치**하면 됩니다!

---

## STEP 1. 레벨 시퀀스(Level Sequence) 에셋 만들기

![STEP 1. 레벨 시퀀스 에셋 생성](images/seq_guide_step1.png)

1. 언리얼 에디터 하단의 **Content Drawer(콘텐츠 브라우저)**를 엽니다.
2. 원하는 폴더(예: `Content/Blueprints` 또는 새 폴더 `Content/Cinematics`)에서 **빈 공간 우클릭**을 합니다.
3. 메뉴에서 **Cinematics(시네마틱) ➔ Level Sequence(레벨 시퀀스)**를 클릭합니다.
4. 생성된 에셋의 이름을 `LS_BossEncounter`로 지정하고 **더블 클릭**하여 하단에 **Sequencer(시퀀서)** 창을 엽니다.

> [!TIP]
> **중요!** 레벨 시퀀스는 **현재 열려 있는 레벨(맵)에 배치된 액터**들을 타임라인에 올려서 조작하는 도구입니다. 작업하기 전에 반드시 **보스(`BP_Char_D`)가 배치되어 있는 스테이지 레벨**을 먼저 열어두세요.

---

## STEP 2. 보스(`BP_Char_D`)를 시퀀서에 추가하고 움직임 넣기

![STEP 2. 보스 트랙 및 애니메이션 설정](images/seq_guide_step2.png)

보스가 꺼져 있다가 전원이 켜지면서 일어서고, 앞으로 걸어 나오거나 무기를 겨누는 연출을 만듭니다.

### 2-1. 시퀀서에 보스 등록하기
1. 레벨 뷰포트(또는 우측 Outliner)에서 맵에 배치된 보스 **`BP_Char_D`**를 클릭해 선택합니다.
2. 하단 **Sequencer** 창 좌측 상단의 **`+ Track` (트랙 추가)** 버튼을 누릅니다.
3. **`Actor To Sequencer` ➔ `Add 'BP_Char_D'`**를 선택하면 타임라인에 `BP_Char_D` 트랙이 추가됩니다.

### 2-2. 보스 기동/위협 애니메이션 넣기
1. 타임라인의 `BP_Char_D` 트랙 옆에 있는 **`+` 아이콘(Track)**을 클릭하고 **`Animation`**을 선택합니다.
2. 검색창에 아래 보스 애니메이션 중 원하는 모션을 검색하여 타임라인에 올립니다 (`Content/Mech_01/animation/` 경로):
   - **`AS_Turn_off_Idle`**: 전원이 꺼진 채 멈춰 있는 대기 모션
   - **`AS_Turn_on`**: 전원이 켜지며 기계가 부팅되고 일어서는 모션 *(추천: 0초~2초 구간)*
   - **`AS_Walk`** / **`AS_Run`**: 보스가 쿵쾅거리며 걸어 나오는 모션
   - **`AS_Shoot_start`**: 정면(주인공 방향)으로 포신을 들어 올려 조준하는 모션 *(추천: 2초~3.5초 구간)*
3. 타임라인에서 애니메이션 막대(Bar)의 양끝을 드래그해 길이를 조절하거나, 두 애니메이션 막대를 살짝 겹치게 두면 두 모션이 자연스럽게 블렌딩(연결)됩니다.

### 2-3. 보스 위치 이동(Transform) 시키기 (선택 사항)
보스가 제자리에서만 움직이지 않고 앞으로 걸어 나오게 하고 싶다면:
1. 타임라인 커서(빨간 선)를 **시작 프레임(`0000`)**에 두고, `BP_Char_D` 하위의 **`Transform`** 트랙 옆 **동그라미(`+`) 키프레임 버튼**을 눌러 시작 위치를 찍습니다.
2. 타임라인 커서를 이동이 끝나는 프레임(예: `0090`)으로 옮긴 뒤, 레벨 뷰포트에서 보스를 앞으로 이동시키고 다시 **`Transform`의 키프레임 버튼**을 누릅니다.

---

## STEP 3. 주인공(홀란드, `BP_Char_B`) 놀라는 모션 설정하기

![STEP 3. 주인공 놀라는 모션 설정](images/seq_guide_step3.png)

보스가 움직일 때 주인공이 깜짝 놀라는 연출은 **두 가지 방법** 중 편한 방식을 선택할 수 있습니다.

### 방법 A. 보스 Details 패널에서 간단하게 지정하기 (가장 쉽고 추천 ⭐)
주인공이 플레이 도중 어느 방향에서 보스에게 다가오든 **그 자리에서 자연스럽게 보스를 바라보며 놀라게** 하고 싶다면 시퀀서에 주인공을 넣을 필요가 없습니다.
1. 레벨에 배치된 **`BP_Char_D` (보스)**를 선택합니다.
2. 우측 **Details** 패널에서 **`Deathmatch | Boss | Cutscene`** 카테고리를 찾습니다.
3. **`Player Surprise Animation`** 슬롯에 아래 애니메이션 중 하나를 넣습니다 (`Content/Characters/Char_B/Char_B_Model_Animation/` 경로):
   - **`Stander_DmgGround_Light_Original`**: 깜짝 놀라 뒤로 움찔하며 경계하는 모션 *(기본 추천)*
   - **`Receive_Uppercut_To_The_Facemixamo_com`**: 보스의 위압감에 크게 뒤로 젖혀지며 놀라는 모션
   - **`Standing_Taunt_Battlecrymixamo_com`**: 놀란 뒤 무기를 고쳐 쥐고 포효하는 모션
4. **`Player Surprise Anim Delay`** 값을 조절해 보스가 움직이기 시작한 뒤 몇 초 뒤에 주인공이 놀랄지 설정합니다 (예: `0.6`초).

### 방법 B. 시퀀서 안에서 주인공 위치와 타이밍까지 직접 연출하기
컷신이 시작될 때 주인공을 특정 위치에 세워두고 영화처럼 정확한 프레임에 놀라게 하고 싶다면:
1. 레벨에 있는 주인공 액터(`BP_Char_B`)를 선택하고, STEP 2와 동일하게 시퀀서의 **`+ Track` ➔ `Actor To Sequencer` ➔ `Add 'BP_Char_B'`**로 추가합니다.
2. `BP_Char_B`의 **`Animation`** 트랙에서 **`Stander_DmgGround_Light_Original`**을 보스가 깨어나는 타이밍(예: `0030` 프레임)에 배치합니다.
3. *(참고)* 시퀀서에서 주인공 애니메이션을 직접 재생할 때는 방법 A의 `Player Surprise Animation`과 겹치지 않도록, `BP_Char_D` Details의 `Player Surprise Animation` 슬롯은 `None`(비움)으로 두시면 됩니다.

---

## STEP 4. 시네마틱 카메라(`CineCameraActor`) 추가 및 카메라 무빙 만들기

![STEP 4. 시네마틱 카메라 생성 및 키프레임 연출](images/seq_guide_step4.png)

레벨 시퀀스의 가장 큰 장점은 **원하는 구도로 카메라를 자유롭게 움직이고 전환(컷 편집)**할 수 있다는 점입니다.

1. **카메라 생성하기**:
   - Sequencer 상단 툴바에 있는 **🎥 카메라 모양 아이콘(`Create a new camera and set it as the current camera cut`)**을 클릭합니다.
   - 클릭하는 순간 시퀀서에 **`CineCameraActor`**와 **`Camera Cuts`** 트랙이 자동으로 생기며, 뷰포트 화면이 즉시 해당 카메라 시점으로 전환됩니다.
2. **시작 구도 잡기 (0초 지점)**:
   - 타임라인 커서를 **`0000` 프레임**에 놓습니다.
   - 뷰포트에서 우클릭 + `WASD`로 이동하여 원하는 첫 화면 구도(예: 어둠 속에 서 있는 보스의 로우 앵글, 또는 주인공 등 뒤에서 보스를 바라보는 숄더뷰)를 잡습니다.
   - `CineCameraActor` 하위의 **`Transform`** 트랙 옆 **동그라미(`+`) 버튼**을 클릭해 첫 번째 키프레임을 찍습니다.
3. **카메라 무빙 만들기 (줌인 / 패닝)**:
   - 타임라인 커서를 뒤쪽(예: `0090` 프레임, 약 3초 지점)으로 옮깁니다.
   - 뷰포트에서 카메라를 보스 얼굴 쪽으로 가까이 다가가게 하거나 주인공이 함께 보이는 각도로 회전시킨 뒤, 다시 **`Transform`의 동그라미(`+`) 버튼**을 누릅니다.
   - 이제 시퀀서의 **재생(▶) 버튼(또는 `Spacebar`)**을 눌러보면 0초부터 3초까지 카메라가 부드럽게 이동하는 것을 바로 확인할 수 있습니다!

> [!IMPORTANT]
> **카메라 컷(`Camera Cuts`) 트랙 확인하기**
> 시퀀스 재생 내내 시네마틱 카메라 시점이 유지되려면, 상단의 **`Camera Cuts`** 트랙 막대가 시퀀스 시작(`0000`)부터 끝(빨간색 종료선)까지 꽉 차 있어야 합니다. 만약 중간에 끊겨 있으면 막대 오른쪽 끝을 드래그해서 빨간색 종료선까지 늘려주세요.

---

## STEP 5. 완성한 레벨 시퀀스를 보스(`BP_Char_D`)에 연결하고 테스트하기

![STEP 5. 보스 Details에 레벨 시퀀스 연결](images/seq_guide_step5.png)

시퀀스 연출이 마음에 들게 완성되었다면, 마지막으로 보스에게 이 시퀀스를 연결합니다.

1. 시퀀서 창에서 **`Ctrl + S`**를 눌러 `LS_BossEncounter`를 저장합니다.
2. 레벨 뷰포트(또는 Outliner)에서 맵에 배치된 보스 **`BP_Char_D`**를 클릭합니다.
3. 우측 **Details** 패널에서 검색창에 `Cutscene`을 입력하거나 **`Deathmatch | Boss | Cutscene`** 카테고리를 엽니다.
4. 각 항목을 다음과 같이 확인/설정합니다:
   - **`bPlayEncounterCutscene`**: ✅ 체크
   - **`Encounter Trigger Distance`**: `2200.0` *(주인공이 이 거리 안으로 들어오면 컷신 시작. 원하면 숫자 조절 가능)*
   - **`Encounter Level Sequence`**: 방금 만든 **`LS_BossEncounter`** 에셋을 드래그 앤 드롭하거나 목록에서 선택!
5. 레벨을 저장(`Ctrl + S`)하고 **Play (PIE)**를 눌러 주인공으로 보스 근처로 걸어가 봅니다.

---

## 🛠️ 자주 묻는 질문 & 수정 팁 (Troubleshooting)

| 증상 / 원하는 연출 | 해결 방법 |
| :--- | :--- |
| **컷신이 끝났는데 시퀀서에서 움직인 보스가 원래 자리로 순간이동해요.** | 시퀀서에서 보스의 `Animation` 또는 `Transform` 트랙을 **우클릭 ➔ Properties ➔ `When Finished`** 항목을 `Keep State`(상태 유지)로 변경하거나, 제자리 연출 애니메이션(`AS_Turn_on`, `AS_Shoot_start`) 위주로 구성하면 자연스럽게 전투 AI로 이어집니다. |
| **컷신 시간을 더 길게(또는 짧게) 바꾸고 싶어요.** | `Encounter Level Sequence`가 연결되어 있으면 C++ 코드의 `EncounterCutsceneDuration` 값 대신 **레벨 시퀀스의 실제 재생 길이(초록색 시작선 ~ 빨간색 종료선)**를 기준으로 컷신이 끝납니다. 시퀀서 타임라인의 **빨간색 세로선(종료 지점)**을 좌우로 드래그해 길이를 조절하세요. |
| **보스전 시작 전에 보스가 가만히 꺼져 있다가 깨어나게 하고 싶어요.** | 코드에서 이미 `bPlayEncounterCutscene`이 켜져 있으면 조우 전까지 보스 AI가 대기 상태(`EncounterStandby`)로 멈춰 있습니다. |
| **카메라를 여러 대 써서 보스 얼굴 ➔ 주인공 얼굴로 화면을 전환(컷 편집)하고 싶어요.** | 시퀀서 상단의 🎥 버튼으로 두 번째 카메라(`CineCameraActor2`)를 만든 뒤, 주인공 얼굴이 잘 보이게 배치합니다. 그다음 상단 **`Camera Cuts` 트랙 옆의 `+ Camera` 버튼**을 원하는 시간대에 눌러 `CineCameraActor2`를 선택하면 그 순간 화면이 주인공 쪽 카메라로 탁 전환됩니다! |

