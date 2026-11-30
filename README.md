# Eat, Lying, Being Cow (먹고 눕고 소되라)

> "Lie down right after eating, and you'll turn into a cow!"

A short, comedic low-poly simulation based on an old Korean saying. Spend three days in a tiny studio apartment, eat food from around the world, and flop onto the bed or sofa. What you eat and how fast you lie down decide what you become on the third night.

Made for **Game Off 2026** with Unreal Engine 5.8 (C++).
https://mesenghe.itch.io/eat-lying-being-cow

## How to play

- **Left-click to play.** A run takes about 5 minutes.
- **Pick** up to 2 of the 4 dishes on the table, with no time limit. Hover over a dish to see where it's from, or click the button by the table to look closer. You can also skip the meal.
- **Lie down** on the bed or sofa as soon as you finish. The sooner you lie down, the more cow you become. Stay up and you'll probably stay human.
- Press **Tab** to see what you've eaten so far.
- After nine meals, see what you turned into and drag to spin it around. There are 17 possible results to collect in the Cow Dex; click ??? for a hint. The Food Dex lists all 42 dishes.
- Starts in English. Korean is available in Settings on the title screen.

Your birth date and gender are used only for the current run and are never saved.

## Build from source

Requirements: Windows 10 or later (64-bit), Unreal Engine 5.8, Visual Studio with the C++ game development workload, and Git LFS.

1. Install Git LFS and run `git lfs install` **before** cloning. All game assets are stored in LFS.
2. Clone the repository.
3. Right-click `Eat_Lying_BeingCow.uproject`, choose **Generate Visual Studio project files**, then build the `Development Editor` configuration.
4. Open the project and play `Content/Maps/L_Room`.

Automated tests are under `EatLyingBeingCow` in Session Frontend > Automation. `Tools/package_windows.ps1` makes a Windows package.

## Project layout

| Path | Contents |
| --- | --- |
| `Source/` | Game code (C++) and automated tests |
| `Content/` | Map, Blueprints, meshes, materials, sounds, localization |
| `Data/` | Source data: food, cow and zodiac tables, Korean translation, fonts, audio |
| `Tools/` | Editor Python scripts that generate assets, localization and packaging scripts |
| `Agent/` | Design document, task documents and working rules for the AI agents (Korean) |

## AI usage

This game was made with extensive use of generative AI (Claude, GPT, Gemini). A human directed the idea and design, made the decisions, and play-tested the game. AI wrote most of the code and text, and wrote the scripts that generate the meshes, icons and sounds. The task history is in `Agent/`.

## Credits

- Font: Noto Sans KR, SIL Open Font License 1.1 (`Data/Fonts/OFL.txt`)
- Sounds and music: synthesized with a script in this repository (`Tools/Audio/setup_sounds.py`)
- Engine: Unreal Engine

---

# 먹고 눕고 소되라

"먹고 바로 누우면 소 된다"는 말에서 출발한 짧은 코믹 로우폴리 시뮬레이션입니다. 작은 원룸에서 3일 동안 세계 음식을 먹고 침대나 소파에 누우면, 3일째 밤에 무엇이 되었는지 알 수 있습니다. **Game Off 2026** 출품작이며 Unreal Engine 5.8(C++)로 만들었습니다.

## 놀이 방법

- **마우스 왼쪽 클릭**으로 하고, 한 판은 5분 안팎입니다.
- 식탁의 음식 4개 중 2개까지 시간제한 없이 **고르면** 식탁으로 걸어가 먹습니다. 음식에 마우스를 올리면 나라가 나오고, 식탁 옆 버튼으로 가까이 볼 수 있습니다. 안 먹고 잘 수도 있습니다.
- 다 먹으면 침대나 소파에 **누우세요.** 빨리 누울수록 소에 가까워지고, 늦으면 사람으로 남기 쉽습니다.
- **Tab** 키로 지금까지 먹은 음식을 볼 수 있습니다.
- 9끼가 지나면 결과가 나오고, 마우스로 끌어 돌려 볼 수 있습니다. 17가지 결과를 도감에 모으고, ???를 누르면 힌트가 나옵니다. 음식 도감에는 42종이 모두 있습니다.
- 처음에는 영어로 나오며 설정에서 한국어로 바꿀 수 있습니다.

생년월일과 성별은 그 판에서만 쓰고 저장하지 않습니다.

## 빌드 방법

64비트 Windows 10 이상, Unreal Engine 5.8, Visual Studio(C++ 게임 개발), Git LFS가 필요합니다.

1. Git LFS를 설치하고 `git lfs install`을 실행한 **뒤에** 저장소를 복제합니다. 게임 에셋은 모두 LFS에 있습니다.
2. `Eat_Lying_BeingCow.uproject`를 우클릭해 **Generate Visual Studio project files**를 누르고 `Development Editor`로 빌드합니다.
3. 프로젝트를 열고 `Content/Maps/L_Room`을 실행합니다.

## AI 사용

이 게임은 생성형 AI(Claude, GPT, Gemini)를 많이 사용해 만들었습니다. 구상과 설계 방향, 결정, 플레이 확인은 사람이 했고, 코드와 문구는 대부분 AI가 작성했습니다. 모델, 아이콘, 소리는 AI가 쓴 스크립트로 만들었습니다. 작업 기록은 `Agent/`에 있습니다.
