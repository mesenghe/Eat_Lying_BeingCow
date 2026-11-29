// 사운드 데이터 에셋(DA_ELB_SoundConfig), 5종 음원 에셋 연결·루프 설정, 먹기·눕기·변신·버튼·배경음악 재생 트리거를 검증한다.

#include "../ELB_AudioComponent.h"
#include "../ELB_DiningTable.h"
#include "../ELB_GameMode.h"
#include "../ELB_SoundConfigDataAsset.h"
#include "../ELB_TransformComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundWave.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_SoundAssetsAndTriggersTest, "EatLyingBeingCow.Sound.AssetsAndTriggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_SoundAssetsAndTriggersTest::RunTest(const FString& Parameters)
{
	const UELB_SoundConfigDataAsset* ConfigAsset = LoadObject<UELB_SoundConfigDataAsset>(nullptr,
		TEXT("/Game/Audio/DA_ELB_SoundConfig.DA_ELB_SoundConfig"));
	if (!TestNotNull(TEXT("DA_ELB_SoundConfig 로드"), ConfigAsset))
	{
		return false;
	}

	const struct
	{
		const TCHAR* Label;
		USoundBase* Sound;
		bool bExpectLooping;
	} SoundChecks[] = {
		{ TEXT("EatSound"), ConfigAsset->EatSound, false },
		{ TEXT("LieDownSound"), ConfigAsset->LieDownSound, false },
		{ TEXT("TransformSound"), ConfigAsset->TransformSound, false },
		{ TEXT("ButtonClickSound"), ConfigAsset->ButtonClickSound, false },
		{ TEXT("BackgroundMusic"), ConfigAsset->BackgroundMusic, true },
	};

	TSet<FString> UniquePaths;
	for (const auto& Check : SoundChecks)
	{
		if (!TestNotNull(*FString::Printf(TEXT("%s 지정됨"), Check.Label), Check.Sound))
		{
			return false;
		}
		TestTrue(*FString::Printf(TEXT("%s 재생 길이 보유"), Check.Label), Check.Sound->GetDuration() > 0.05f);
		TestFalse(*FString::Printf(TEXT("%s 고유 에셋"), Check.Label), UniquePaths.Contains(Check.Sound->GetPathName()));
		UniquePaths.Add(Check.Sound->GetPathName());

		if (const USoundWave* Wave = Cast<USoundWave>(Check.Sound))
		{
			TestEqual(*FString::Printf(TEXT("%s 루프 여부"), Check.Label), Wave->bLooping != 0, Check.bExpectLooping);
		}
	}

	UClass* TableBPClass = LoadClass<AELB_DiningTable>(nullptr, TEXT("/Game/Blueprints/BP_Table.BP_Table_C"));
	UClass* GameModeBPClass = LoadClass<AELB_GameMode>(nullptr, TEXT("/Game/Blueprints/BP_ELB_GameMode.BP_ELB_GameMode_C"));
	if (!TestNotNull(TEXT("BP_Table 로드"), TableBPClass) || !TestNotNull(TEXT("BP_ELB_GameMode 로드"), GameModeBPClass) || GEngine == nullptr)
	{
		return false;
	}

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false,
		MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("ELBSoundTestWorld")));
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(TestWorld);
	ON_SCOPE_EXIT
	{
		if (TestWorld->HasBegunPlay())
		{
			TestWorld->EndPlay(EEndPlayReason::Quit);
		}
		GEngine->DestroyWorldContext(TestWorld);
		TestWorld->DestroyWorld(false);
	};

	AELB_DiningTable* Table = TestWorld->SpawnActor<AELB_DiningTable>(TableBPClass);
	AELB_GameMode* GameMode = TestWorld->SpawnActor<AELB_GameMode>(GameModeBPClass);
	TestWorld->InitializeActorsForPlay(FURL());
	if (AWorldSettings* WorldSettings = TestWorld->GetWorldSettings())
	{
		WorldSettings->NotifyBeginPlay();
	}

	if (!TestNotNull(TEXT("게임 모드 스폰"), GameMode) || !TestNotNull(TEXT("식탁 스폰"), Table))
	{
		return false;
	}
	TestTrue(TEXT("BP_ELB_GameMode에 DA_ELB_SoundConfig 연결됨"), GameMode->GetSoundConfig() == ConfigAsset);

	UELB_AudioComponent* AudioComp = GameMode->GetAudioComponent();
	UELB_TransformComponent* TransformComp = GameMode->GetTransformComponent();
	if (!TestNotNull(TEXT("AudioComponent 존재"), AudioComp) || !TestNotNull(TEXT("TransformComponent 존재"), TransformComp))
	{
		return false;
	}

	TestEqual(TEXT("시작 시 배경음악 재생 시작"), AudioComp->GetPlayedCount(EELB_SoundEvent::BackgroundMusic), 1);

	AudioComp->PlayButtonClickSound();
	TestEqual(TEXT("버튼 클릭 효과음 호출"), AudioComp->GetPlayedCount(EELB_SoundEvent::ButtonClick), 1);

	FELB_PlayerProfile Profile;
	Profile.BirthYear = 1995;
	Profile.BirthMonth = 6;
	Profile.BirthDay = 15;
	TestTrue(TEXT("사운드 검증용 판 시작"), GameMode->StartRun(Profile));

	GameMode->TryPickFood(*Table, 0);
	GameMode->TryPickFood(*Table, 1);
	TestEqual(TEXT("고르기만 하면 먹는 소리 없음"), AudioComp->GetPlayedCount(EELB_SoundEvent::Eat), 0);

	GameMode->NotifyFoodEaten(0);
	GameMode->NotifyFoodEaten(1);
	TestEqual(TEXT("음식 2개 섭취 시 먹는 소리 2회"), AudioComp->GetPlayedCount(EELB_SoundEvent::Eat), 2);

	GameMode->TryLieDown();
	TestEqual(TEXT("가구로 걸어가는 중에는 눕는 소리 미발생"), AudioComp->GetPlayedCount(EELB_SoundEvent::LieDown), 0);

	GameMode->NotifyPlayerLaidDown();
	TestEqual(TEXT("실제로 가구에 누운 순간 눕는 소리 1회"), AudioComp->GetPlayedCount(EELB_SoundEvent::LieDown), 1);

	FELB_JudgeResult Result;
	Result.Outcome = EELB_JudgeOutcome::Cow;
	Result.TopCategory = EELB_CowCategory::Korea;
	Result.CowPower = 240.0f;
	TransformComp->PlaySequence(Result);
	TransformComp->TickComponent(1.2f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("3일차 밤 변신 순간 음매 소리 1회"), AudioComp->GetPlayedCount(EELB_SoundEvent::Transform), 1);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
