// 고른 음식의 순서, 개수 제한, 먹은 상태 규칙을 확인한다.

#include "../ELB_DiningTable.h"
#include "../ELB_GameMode.h"
#include "../ELB_MealOrder.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealOrderTest, "EatLyingBeingCow.MealOrder.PickAndEat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_MealOrderTest::RunTest(const FString& Parameters)
{
	FELB_MealOrder Order;
	Order.Reset(2);
	TestEqual(TEXT("고르기 전에는 먹을 차례 없음"), Order.GetNextSlot(), static_cast<int32>(INDEX_NONE));
	TestFalse(TEXT("차례가 없으면 먹지 못함"), Order.MarkEaten(INDEX_NONE));
	TestFalse(TEXT("고르기 전에는 끝나지 않음"), Order.IsFinished());

	TestTrue(TEXT("첫 음식 고르기"), Order.TryPick(3));
	TestFalse(TEXT("같은 음식은 다시 고르지 못함"), Order.TryPick(3));
	TestFalse(TEXT("한 개만 고르면 더 고를 수 있음"), Order.IsFullyPicked());

	// 첫 음식을 다 먹은 뒤에 두 번째를 골라도 된다.
	TestTrue(TEXT("첫 음식 먹기"), Order.MarkEaten(3));
	TestFalse(TEXT("한 개만 먹으면 끝나지 않음"), Order.IsFinished());
	TestFalse(TEXT("먹은 음식은 다시 고르지 못함"), Order.TryPick(3));
	TestTrue(TEXT("두 번째 음식 고르기"), Order.TryPick(0));
	TestFalse(TEXT("세 번째 음식은 고르지 못함"), Order.TryPick(1));
	TestFalse(TEXT("두 번째를 먹기 전에는 끝나지 않음"), Order.IsFinished());
	TestTrue(TEXT("두 번째 음식 먹기"), Order.MarkEaten(0));
	TestTrue(TEXT("두 개를 다 먹으면 끝남"), Order.IsFinished());

	// 고른 순서대로만 먹는다.
	Order.Reset(2);
	TestEqual(TEXT("새 끼니는 먹은 개수 0"), Order.GetEatenCount(), 0);
	Order.TryPick(2);
	Order.TryPick(1);
	TestEqual(TEXT("먼저 고른 음식이 먼저"), Order.GetNextSlot(), 2);
	TestFalse(TEXT("차례가 아닌 음식은 먹지 못함"), Order.MarkEaten(1));
	Order.MarkEaten(2);
	TestEqual(TEXT("다음 차례는 나중에 고른 음식"), Order.GetNextSlot(), 1);

	return true;
}

// 캐릭터 없이 게임 모드만으로 고르기 시간, 식후 타이머 시작, 길이 막혔을 때의 처리를 확인한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealOrderGameModeTest, "EatLyingBeingCow.MealOrder.EatAtTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_MealOrderGameModeTest::RunTest(const FString& Parameters)
{
	UClass* TableBPClass = LoadClass<AELB_DiningTable>(nullptr, TEXT("/Game/Blueprints/BP_Table.BP_Table_C"));
	UClass* GameModeBPClass = LoadClass<AELB_GameMode>(nullptr, TEXT("/Game/Blueprints/BP_ELB_GameMode.BP_ELB_GameMode_C"));
	if (!TestNotNull(TEXT("BP_Table 로드"), TableBPClass) || !TestNotNull(TEXT("BP_ELB_GameMode 로드"), GameModeBPClass))
	{
		return false;
	}

	auto RunInTempWorld = [&](TFunctionRef<void(AELB_GameMode&, AELB_DiningTable&)> Body)
	{
		UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false, MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("ELBMealOrderWorld")));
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

		if (TestNotNull(TEXT("임시 월드 식탁 스폰"), Table) && TestNotNull(TEXT("임시 월드 게임 모드 스폰"), GameMode))
		{
			Body(*GameMode, *Table);
		}
	};

	using EPhase = FELB_MealHudState::EPhase;
	FELB_PlayerProfile Profile;
	Profile.BirthYear = 1995;
	Profile.BirthMonth = 6;
	Profile.BirthDay = 15;

	// 1) 고르기만 하면 음식이 남아 있고, 다 먹어야 식후 타이머가 시작된다.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		GameMode.StartRun(Profile);
		TestTrue(TEXT("첫 음식 고르기"), GameMode.TryPickFood(Table, 2));
		TestTrue(TEXT("고른 음식은 식탁에 남음"), Table.IsFoodServed(2));
		TestTrue(TEXT("HUD에 고름 표시"), GameMode.GetMealHudState().Foods[2].bPicked);
		TestTrue(TEXT("두 번째 음식 고르기"), GameMode.TryPickFood(Table, 0));
		TestFalse(TEXT("세 번째는 고르지 못함"), GameMode.TryPickFood(Table, 1));
		TestTrue(TEXT("다 고르면 먹는 중"), GameMode.GetMealHudState().Phase == EPhase::Eating);
		TestFalse(TEXT("먹기 전에는 눕지 못함"), GameMode.TryLieDown());

		GameMode.NotifyFoodEaten(0);
		TestTrue(TEXT("차례가 아니면 먹지 않음"), Table.IsFoodServed(0));
		GameMode.Tick(2.0f);
		GameMode.NotifyFoodEaten(2);
		TestFalse(TEXT("먹으면 식탁에서 사라짐"), Table.IsFoodServed(2));
		TestTrue(TEXT("하나만 먹으면 아직 먹는 중"), GameMode.GetMealHudState().Phase == EPhase::Eating);
		GameMode.NotifyFoodEaten(0);
		TestTrue(TEXT("다 먹으면 식후"), GameMode.GetMealHudState().Phase == EPhase::AfterMeal);
		TestEqual(TEXT("식후 배율은 처음부터"), GameMode.GetMealHudState().CurrentMultiplier, 2.0f);
		TestTrue(TEXT("다 먹은 뒤 눕기"), GameMode.TryLieDown());
	});

	// 2) 고르는 시간은 제한이 없고, 고른 뒤 도착하지 못하면 5초 뒤에 진행된다.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		GameMode.StartRun(Profile);
		GameMode.Tick(120.0f);
		TestTrue(TEXT("오래 기다려도 고르는 중"), GameMode.GetMealHudState().Phase == EPhase::Table);
		TestEqual(TEXT("저절로 사라지는 음식 없음"), Table.GetServedFoodSlotIndices().Num(), 4);
		GameMode.TryPickFood(Table, 0);
		GameMode.TryPickFood(Table, 1);
		GameMode.Tick(5.1f);
		TestTrue(TEXT("먹지 못하고 오래 지나면 식후로 진행"), GameMode.GetMealHudState().Phase == EPhase::AfterMeal);
	});

	// 3) 안 먹고 누우면 다음 끼니로 가고, 9끼 모두 안 먹으면 사람 그대로다.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		GameMode.StartRun(Profile);
		for (int32 Meal = 0; Meal < 9; ++Meal)
		{
			TestTrue(*FString::Printf(TEXT("%d끼 안 먹고 눕기"), Meal + 1), GameMode.TryLieDown());
			GameMode.NotifyPlayerLaidDown();
			GameMode.Tick(3.5f);
		}
		TestTrue(TEXT("9끼가 끝남"), GameMode.GetMealHudState().Phase == EPhase::Finished);
		TestTrue(TEXT("안 먹고만 자면 사람 그대로"), GameMode.GetFinalJudgeResult().Outcome == EELB_JudgeOutcome::Human);
		TestEqual(TEXT("소력 0"), GameMode.GetFinalJudgeResult().CowPower, 0.0f);
		TestEqual(TEXT("소 부위 없음"), GameMode.GetCowPartStage(), 0);
	});

	// 4) 하나만 먹고 누우면 먹은 하나만 반영되고, 고른 음식을 먹기 전에는 눕지 못한다.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		GameMode.StartRun(Profile);
		GameMode.TryPickFood(Table, 1);
		TestFalse(TEXT("고른 음식을 먹기 전에는 눕지 못함"), GameMode.TryLieDown());
		GameMode.NotifyFoodEaten(1);
		TestTrue(TEXT("하나 먹고 더 고를 수 있음"), GameMode.GetMealHudState().Phase == EPhase::Table);
		TestTrue(TEXT("하나만 먹고 눕기"), GameMode.TryLieDown());
		GameMode.NotifyPlayerLaidDown();
		GameMode.Tick(3.5f);
		TestEqual(TEXT("다음 끼니로 진행"), GameMode.GetMealIndex(), 1);
	});

	// 5) 제때 눕지 않은 끼니가 많으면 사람으로 남는다(바로 누운 끼니 2번, 버틴 끼니 7번).
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		GameMode.StartRun(Profile);
		for (int32 Meal = 0; Meal < 9; ++Meal)
		{
			GameMode.TryPickFood(Table, 0);
			GameMode.TryPickFood(Table, 1);
			GameMode.NotifyFoodEaten(0);
			GameMode.NotifyFoodEaten(1);
			if (Meal < 2)
			{
				GameMode.TryLieDown();
				GameMode.NotifyPlayerLaidDown();
				GameMode.Tick(3.5f);
			}
			else
			{
				GameMode.Tick(20.0f);
			}
		}
		TestTrue(*FString::Printf(TEXT("많이 버티면 사람 그대로(소력 %.0f)"), GameMode.GetFinalJudgeResult().CowPower),
			GameMode.GetFinalJudgeResult().Outcome == EELB_JudgeOutcome::Human);
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
