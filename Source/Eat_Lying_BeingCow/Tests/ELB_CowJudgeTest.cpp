// 판정 계산(ELB_CowJudge)과 소 부위 발현 시점(ELB_GameMode)을 검증한다. 에디터의 Session Frontend → Automation에서 `EatLyingBeingCow`로 찾아 실행한다.

#include "../ELB_CowJudge.h"
#include "../ELB_DiningTable.h"
#include "../ELB_GameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// GDD 9번 `밸런스 시작값`의 눕기 배율 구간.
	TArray<FELB_LieDownTier> MakeStartingTiers()
	{
		return { FELB_LieDownTier(2.0f, 2.0f), FELB_LieDownTier(5.0f, 1.5f), FELB_LieDownTier(10.0f, 1.0f) };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowJudgeLieDownMultiplierTest, "EatLyingBeingCow.CowJudge.LieDownMultiplier",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 구간 안, 구간 경계, 모든 구간을 넘은 경우의 배율을 확인한다.
bool FELB_CowJudgeLieDownMultiplierTest::RunTest(const FString& Parameters)
{
	const TArray<FELB_LieDownTier> Tiers = MakeStartingTiers();
	TestEqual(TEXT("0초는 x2.0"), ELB_CowJudge::GetLieDownMultiplier(Tiers, 0.3f, 0.0f), 2.0f);
	TestEqual(TEXT("1.9초는 x2.0"), ELB_CowJudge::GetLieDownMultiplier(Tiers, 0.3f, 1.9f), 2.0f);
	TestEqual(TEXT("정확히 2초는 x1.5"), ELB_CowJudge::GetLieDownMultiplier(Tiers, 0.3f, 2.0f), 1.5f);
	TestEqual(TEXT("7초는 x1.0"), ELB_CowJudge::GetLieDownMultiplier(Tiers, 0.3f, 7.0f), 1.0f);
	TestEqual(TEXT("10초는 버팀 x0.3"), ELB_CowJudge::GetLieDownMultiplier(Tiers, 0.3f, 10.0f), 0.3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowJudgeFoodScoreTest, "EatLyingBeingCow.CowJudge.FoodScore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 태그 1개 음식은 전부, 태그 2개 음식은 반씩 받는지 확인한다.
bool FELB_CowJudgeFoodScoreTest::RunTest(const FString& Parameters)
{
	FELB_CategoryScores Scores;
	ELB_CowJudge::AddFoodScore(Scores, { EELB_CowCategory::Korea }, 10.0f, 1.5f);
	ELB_CowJudge::AddFoodScore(Scores, { EELB_CowCategory::Korea, EELB_CowCategory::China }, 10.0f, 2.0f);

	TestEqual(TEXT("한국 = 15 + 10"), Scores.FindRef(EELB_CowCategory::Korea), 25.0f);
	TestEqual(TEXT("중국 = 10"), Scores.FindRef(EELB_CowCategory::China), 10.0f);
	TestEqual(TEXT("먹지 않은 계열은 0"), Scores.FindRef(EELB_CowCategory::Japan), 0.0f);

	// 짜장면(한국+중국) x2.0, 행운 계열 중국 x1.5, 소띠 x1.1: 한국 10 x 1.1 = 11, 중국 10 x 1.5 x 1.1 = 16.5.
	FELB_ScoreBonus Bonus;
	Bonus.LuckyCategory = EELB_CowCategory::China;
	Bonus.LuckyMultiplier = 1.5f;
	Bonus.GlobalMultiplier = 1.1f;
	FELB_CategoryScores BonusScores;
	ELB_CowJudge::AddFoodScore(BonusScores, { EELB_CowCategory::Korea, EELB_CowCategory::China }, 10.0f, 2.0f, Bonus);
	TestEqual(TEXT("보정: 한국 = 11"), BonusScores.FindRef(EELB_CowCategory::Korea), 11.0f, 0.001f);
	TestEqual(TEXT("보정: 중국(행운) = 16.5"), BonusScores.FindRef(EELB_CowCategory::China), 16.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowJudgeOutcomeTest, "EatLyingBeingCow.CowJudge.Outcome",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 소력 구간별 결과와 1위 계열, 순도, 동점 처리를 확인한다.
bool FELB_CowJudgeOutcomeTest::RunTest(const FString& Parameters)
{
	const FELB_JudgeThresholds Thresholds;

	// 끝까지 버틴 경우(GDD 참고값 54): 사람 그대로.
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Korea, 54.0f);
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(Scores, Thresholds);
		TestTrue(TEXT("소력 54는 사람 그대로"), Result.Outcome == EELB_JudgeOutcome::Human);
	}

	// 소력 180(GDD 참고값, 모두 x1.0): 반인반소.
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Japan, 120.0f);
		Scores.Add(EELB_CowCategory::Dairy, 60.0f);
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(Scores, Thresholds);
		TestTrue(TEXT("소력 180은 반인반소"), Result.Outcome == EELB_JudgeOutcome::HalfCow);
		TestEqual(TEXT("소력 합계"), Result.CowPower, 180.0f);
	}

	// 소력 정확히 200: 1위 계열의 소, 순도 계산.
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Korea, 150.0f);
		Scores.Add(EELB_CowCategory::China, 50.0f);
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(Scores, Thresholds);
		TestTrue(TEXT("소력 200은 소"), Result.Outcome == EELB_JudgeOutcome::Cow);
		TestTrue(TEXT("1위는 한국"), Result.TopCategory == EELB_CowCategory::Korea);
		TestEqual(TEXT("순도 75%"), Result.PurityPercent, 75.0f);
	}

	// 동점이면 계열 목록 순서가 앞선 쪽(유제품이 일본보다 앞).
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Japan, 110.0f);
		Scores.Add(EELB_CowCategory::Dairy, 110.0f);
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(Scores, Thresholds);
		TestTrue(TEXT("동점은 유제품"), Result.TopCategory == EELB_CowCategory::Dairy);
	}

	// 아무것도 먹지 않음: 소력 0, 순도 0.
	{
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(FELB_CategoryScores(), Thresholds);
		TestEqual(TEXT("소력 0"), Result.CowPower, 0.0f);
		TestEqual(TEXT("순도 0"), Result.PurityPercent, 0.0f);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowJudgeHybridGoldenTest, "EatLyingBeingCow.CowJudge.HybridGolden",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 잡종소 경계(1위의 10%)와 황금소 조건 세 가지, 황금소 우선순위를 확인한다.
bool FELB_CowJudgeHybridGoldenTest::RunTest(const FString& Parameters)
{
	const FELB_JudgeThresholds Thresholds;

	// 한국 110, 일본 100: 차이 10 < 11 → 잡종소(한우 × 와규).
	FELB_CategoryScores CloseScores;
	CloseScores.Add(EELB_CowCategory::Korea, 110.0f);
	CloseScores.Add(EELB_CowCategory::Japan, 100.0f);
	{
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(CloseScores, Thresholds);
		TestTrue(TEXT("차이가 작으면 잡종소"), Result.Outcome == EELB_JudgeOutcome::Hybrid);
		TestTrue(TEXT("잡종소 1위 한국"), Result.TopCategory == EELB_CowCategory::Korea);
		TestTrue(TEXT("잡종소 2위 일본"), Result.SecondCategory == EELB_CowCategory::Japan);
	}

	// 한국 112, 일본 100: 차이 12 ≥ 11.2 → 한우.
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Korea, 112.0f);
		Scores.Add(EELB_CowCategory::Japan, 100.0f);
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(Scores, Thresholds);
		TestTrue(TEXT("차이가 10% 이상이면 소"), Result.Outcome == EELB_JudgeOutcome::Cow);
	}

	// 소력이 200 미만이면 점수가 비슷해도 반인반소.
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Korea, 80.0f);
		Scores.Add(EELB_CowCategory::Japan, 75.0f);
		TestTrue(TEXT("소력 부족이면 잡종소 아님"), ELB_CowJudge::Judge(Scores, Thresholds).Outcome == EELB_JudgeOutcome::HalfCow);
	}

	// 황금소: 소띠 + 9끼 모두 즉시 + 순도 35% 이상(여기서는 약 52%). 잡종소 조건보다 우선한다.
	FELB_GoldenCheck Golden;
	Golden.bOxYear = true;
	Golden.bAllMealsImmediate = true;
	{
		const FELB_JudgeResult Result = ELB_CowJudge::Judge(CloseScores, Thresholds, Golden);
		TestTrue(TEXT("조건을 모두 채우면 황금소(잡종소보다 우선)"), Result.Outcome == EELB_JudgeOutcome::Golden);
	}

	FELB_GoldenCheck NotOx = Golden;
	NotOx.bOxYear = false;
	TestTrue(TEXT("소띠가 아니면 황금소 아님"), ELB_CowJudge::Judge(CloseScores, Thresholds, NotOx).Outcome == EELB_JudgeOutcome::Hybrid);

	FELB_GoldenCheck NotImmediate = Golden;
	NotImmediate.bAllMealsImmediate = false;
	TestTrue(TEXT("한 끼라도 즉시가 아니면 황금소 아님"), ELB_CowJudge::Judge(CloseScores, Thresholds, NotImmediate).Outcome == EELB_JudgeOutcome::Hybrid);

	// 순도 경계: 35%면 황금소, 34%면 아니다(소력 300).
	for (const float TopShare : { 35.0f, 34.0f })
	{
		FELB_CategoryScores Scores;
		Scores.Add(EELB_CowCategory::Korea, TopShare * 3.0f);
		Scores.Add(EELB_CowCategory::Japan, 22.0f * 3.0f);
		Scores.Add(EELB_CowCategory::USA, 22.0f * 3.0f);
		Scores.Add(EELB_CowCategory::UK, (56.0f - TopShare) * 3.0f);
		const bool bGolden = ELB_CowJudge::Judge(Scores, Thresholds, Golden).Outcome == EELB_JudgeOutcome::Golden;
		TestEqual(*FString::Printf(TEXT("순도 %.0f%% 황금소 여부"), TopShare), bGolden, TopShare >= 35.0f);
	}

	{
		FELB_CategoryScores LowScores;
		LowScores.Add(EELB_CowCategory::Korea, 150.0f);
		TestTrue(TEXT("소력 부족이면 황금소 아님"), ELB_CowJudge::Judge(LowScores, Thresholds, Golden).Outcome == EELB_JudgeOutcome::HalfCow);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowJudgeCowPartStageTest, "EatLyingBeingCow.CowJudge.CowPartStage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// GDD 시작값(소력 40 귀 → 80 꼬리 → 120 뿔 → 160 코)의 경계와 소력 합계를 확인한다.
bool FELB_CowJudgeCowPartStageTest::RunTest(const FString& Parameters)
{
	const TArray<float> Thresholds = { 40.0f, 80.0f, 120.0f, 160.0f };
	TestEqual(TEXT("소력 0은 0단계"), ELB_CowJudge::GetCowPartStage(Thresholds, 0.0f), 0);
	TestEqual(TEXT("소력 39.9는 0단계"), ELB_CowJudge::GetCowPartStage(Thresholds, 39.9f), 0);
	TestEqual(TEXT("소력 40은 귀(1단계)"), ELB_CowJudge::GetCowPartStage(Thresholds, 40.0f), 1);
	TestEqual(TEXT("소력 80은 꼬리(2단계)"), ELB_CowJudge::GetCowPartStage(Thresholds, 80.0f), 2);
	TestEqual(TEXT("소력 159는 뿔(3단계)"), ELB_CowJudge::GetCowPartStage(Thresholds, 159.0f), 3);
	TestEqual(TEXT("소력 160은 코(4단계)"), ELB_CowJudge::GetCowPartStage(Thresholds, 160.0f), 4);
	TestEqual(TEXT("소력 1000도 4단계"), ELB_CowJudge::GetCowPartStage(Thresholds, 1000.0f), 4);

	FELB_CategoryScores Scores;
	Scores.Add(EELB_CowCategory::Korea, 30.0f);
	Scores.Add(EELB_CowCategory::Dairy, 12.5f);
	TestEqual(TEXT("소력은 계열 점수 합"), ELB_CowJudge::GetCowPower(Scores), 42.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowPartGrowAfterLyingTest, "EatLyingBeingCow.CowJudge.CowPartGrowAfterLying",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 침대·소파 클릭 직후 걸어가는 동안에는 부위가 돋아나지 않고 실제로 누운 뒤에 발현하며, 버팀 끼니도 다음 누움까지 보류되는지 확인한다.
bool FELB_CowPartGrowAfterLyingTest::RunTest(const FString& Parameters)
{
	UClass* TableBPClass = LoadClass<AELB_DiningTable>(nullptr, TEXT("/Game/Blueprints/BP_Table.BP_Table_C"));
	UClass* GameModeBPClass = LoadClass<AELB_GameMode>(nullptr, TEXT("/Game/Blueprints/BP_ELB_GameMode.BP_ELB_GameMode_C"));
	if (!TestNotNull(TEXT("BP_Table 로드"), TableBPClass) || !TestNotNull(TEXT("BP_ELB_GameMode 로드"), GameModeBPClass) || GEngine == nullptr)
	{
		return false;
	}

	auto RunInTempWorld = [&](TFunctionRef<void(AELB_GameMode&, AELB_DiningTable&)> Body)
	{
		UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false, MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("ELBCowPartTimingWorld")));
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

	FELB_PlayerProfile Profile;
	Profile.BirthYear = 1995;
	Profile.BirthMonth = 6;
	Profile.BirthDay = 15;
	Profile.YearBasis = EELB_ZodiacYearBasis::SolarYear;
	Profile.Gender = EELB_Gender::Female;

	// 1) 일반 눕기: 클릭 직후·걸어가는 동안에는 0단계 유지 → NotifyPlayerLaidDown 뒤 0.3초 경과 시 1단계 발현.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		TestTrue(TEXT("판 시작 성공"), GameMode.StartRun(Profile));
		TestTrue(TEXT("1번 음식 고르기"), GameMode.TryPickFood(Table, 0));
		TestTrue(TEXT("2번 음식 고르기"), GameMode.TryPickFood(Table, 1));
		GameMode.NotifyFoodEaten(0);
		GameMode.NotifyFoodEaten(1);
		TestTrue(TEXT("즉시 눕기 확정(배율 x2.0, 소력 40 이상)"), GameMode.TryLieDown());

		TestEqual(TEXT("가구 클릭 직후에는 부위 단계 0"), GameMode.GetCowPartStage(), 0);
		TestEqual(TEXT("가구 클릭 직후 HUD 부위 단계도 0"), GameMode.GetMealHudState().CowPartStage, 0);

		GameMode.Tick(0.6f);
		GameMode.Tick(0.6f);
		TestEqual(TEXT("가구로 걸어가는 동안(1.2초) 부위 단계 0 유지"), GameMode.GetCowPartStage(), 0);

		GameMode.NotifyPlayerLaidDown();
		GameMode.Tick(0.1f);
		TestEqual(TEXT("누운 직후 0.1초에는 아직 0단계"), GameMode.GetCowPartStage(), 0);

		GameMode.Tick(0.25f);
		TestEqual(TEXT("누운 뒤 0.3초 경과 시 귀(1단계) 발현"), GameMode.GetCowPartStage(), 1);
		TestEqual(TEXT("HUD 부위 단계도 1단계로 갱신"), GameMode.GetMealHudState().CowPartStage, 1);
	});

	// 2) 버팀 끼니 보류: 7끼 연속 버팀(최소 소력 42 >= 40) 동안에는 0단계 유지 → 8번째 끼니에 실제로 누운 뒤 발현.
	RunInTempWorld([&](AELB_GameMode& GameMode, AELB_DiningTable& Table)
	{
		TestTrue(TEXT("버팀 검증 판 시작"), GameMode.StartRun(Profile));
		for (int32 Meal = 0; Meal < 7; ++Meal)
		{
			TestTrue(TEXT("버팀 끼니 1번 음식 고르기"), GameMode.TryPickFood(Table, 0));
			TestTrue(TEXT("버팀 끼니 2번 음식 고르기"), GameMode.TryPickFood(Table, 1));
			GameMode.NotifyFoodEaten(0);
			GameMode.NotifyFoodEaten(1);
			GameMode.Tick(10.5f);
		}

		TestEqual(TEXT("7끼 연속 버팀(소력 40 초과) 후에도 눕기 전에는 0단계 유지"), GameMode.GetCowPartStage(), 0);

		TestTrue(TEXT("8끼 1번 음식 고르기"), GameMode.TryPickFood(Table, 0));
		TestTrue(TEXT("8끼 2번 음식 고르기"), GameMode.TryPickFood(Table, 1));
		GameMode.NotifyFoodEaten(0);
		GameMode.NotifyFoodEaten(1);
		TestTrue(TEXT("8끼 눕기 확정"), GameMode.TryLieDown());

		GameMode.Tick(0.5f);
		TestEqual(TEXT("8끼 가구로 걸어가는 동안에도 0단계 유지"), GameMode.GetCowPartStage(), 0);

		GameMode.NotifyPlayerLaidDown();
		GameMode.Tick(0.35f);
		TestTrue(TEXT("8끼 실제로 누운 뒤에 보류됐던 소 부위 발현"), GameMode.GetCowPartStage() >= 1);
	});

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
