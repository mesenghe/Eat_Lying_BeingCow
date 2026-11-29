// 실제 음식 데이터와 출제·판정 계산으로 여러 판을 돌려 결과 비율을 로그에 남기고, 모든 결과에 도달하는 경로가 있는지 확인한다.

#include "../ELB_CowJudge.h"
#include "../ELB_GameTypes.h"
#include "../ELB_MealPicker.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr int32 BalanceRunCount = 2000;
	constexpr int32 BalanceMealCount = 9;
	constexpr float BalanceBaseScore = 10.0f;

	// 먹는 방식. Favorite이 있으면 그 계열 음식을 먼저 고르고, 없으면 아무거나 2개 먹는다.
	struct FBalanceStyle
	{
		TOptional<EELB_CowCategory> Favorite;
		float Multiplier = 2.0f;
		bool bOxYear = false;
	};

	// 한 판(9끼)을 계산한다. 배율은 모든 끼니에 똑같이 적용한다.
	FELB_JudgeResult SimulateRun(const TArray<TArray<EELB_CowCategory>>& FoodTags, const FBalanceStyle& Style, FRandomStream& Random)
	{
		FELB_ScoreBonus Bonus;
		Bonus.GlobalMultiplier = Style.bOxYear ? 1.1f : 1.0f;

		FELB_CategoryScores Scores;
		for (int32 Meal = 0; Meal < BalanceMealCount; ++Meal)
		{
			TArray<int32> Served = ELB_MealPicker::PickFoods(FoodTags, 4, Random);
			if (Style.Favorite.IsSet())
			{
				const EELB_CowCategory Favorite = Style.Favorite.GetValue();
				Served.StableSort([&](int32 A, int32 B) { return FoodTags[A].Contains(Favorite) && !FoodTags[B].Contains(Favorite); });
			}
			for (int32 Eaten = 0; Eaten < 2; ++Eaten)
			{
				ELB_CowJudge::AddFoodScore(Scores, FoodTags[Served[Eaten]], BalanceBaseScore, Style.Multiplier, Bonus);
			}
		}

		FELB_GoldenCheck Golden;
		Golden.bOxYear = Style.bOxYear;
		Golden.bAllMealsImmediate = Style.Multiplier >= 2.0f;
		return ELB_CowJudge::Judge(Scores, FELB_JudgeThresholds(), Golden);
	}

	// 결과 이름. 소는 계열 이름, 나머지는 결과 종류다.
	FString GetBalanceOutcomeName(const FELB_JudgeResult& Result)
	{
		switch (Result.Outcome)
		{
		case EELB_JudgeOutcome::Human:
			return TEXT("Human");
		case EELB_JudgeOutcome::HalfCow:
			return TEXT("HalfCow");
		case EELB_JudgeOutcome::Hybrid:
			return TEXT("Hybrid");
		case EELB_JudgeOutcome::Golden:
			return TEXT("Golden");
		default:
			return StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Result.TopCategory));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_RunBalanceTest, "EatLyingBeingCow.RunBalance.Outcomes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_RunBalanceTest::RunTest(const FString& Parameters)
{
	const UDataTable* FoodTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Foods.DT_Foods"));
	if (!TestNotNull(TEXT("DT_Foods 로드"), FoodTable))
	{
		return false;
	}

	TArray<TArray<EELB_CowCategory>> FoodTags;
	for (const TPair<FName, uint8*>& RowPair : FoodTable->GetRowMap())
	{
		FoodTags.Add(reinterpret_cast<const FELB_FoodRow*>(RowPair.Value)->Tags);
	}

	// 먹는 방식 하나를 여러 판 돌려 비율을 로그로 남긴다.
	auto RunStyle = [&](const FString& Label, const FBalanceStyle& Style)
	{
		FRandomStream Random(20261129);
		TMap<FString, int32> Counts;
		float PuritySum = 0.0f;
		for (int32 Run = 0; Run < BalanceRunCount; ++Run)
		{
			const FELB_JudgeResult Result = SimulateRun(FoodTags, Style, Random);
			++Counts.FindOrAdd(GetBalanceOutcomeName(Result));
			PuritySum += Result.PurityPercent;
		}
		Counts.ValueSort(TGreater<int32>());
		TArray<FString> Parts;
		for (const TPair<FString, int32>& Count : Counts)
		{
			Parts.Add(FString::Printf(TEXT("%s %.1f%%"), *Count.Key, Count.Value * 100.0f / BalanceRunCount));
		}
		AddInfo(FString::Printf(TEXT("[%s] 평균 순도 %.1f%% / %s"), *Label, PuritySum / BalanceRunCount, *FString::Join(Parts, TEXT(", "))));
		return Counts;
	};

	FBalanceStyle AnyFood;
	TestTrue(TEXT("잡종소가 나올 수 있음"), RunStyle(TEXT("아무거나, 즉시"), AnyFood).FindRef(TEXT("Hybrid")) > 0);

	AnyFood.Multiplier = 1.0f;
	TestEqual(TEXT("x1.0으로만 누우면 반인반소"), RunStyle(TEXT("아무거나, x1.0"), AnyFood).FindRef(TEXT("HalfCow")), BalanceRunCount);

	AnyFood.Multiplier = 0.3f;
	TestEqual(TEXT("끝까지 버티면 사람"), RunStyle(TEXT("아무거나, 버팀"), AnyFood).FindRef(TEXT("Human")), BalanceRunCount);

	// 계열마다 좋아하는 음식만 고르면 그 소가 될 수 있고, 소띠면 황금소도 될 수 있어야 한다.
	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		const FString Name = StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
		FBalanceStyle Style;
		Style.Favorite = Category;
		TestTrue(*FString::Printf(TEXT("%s 소에 도달하는 판이 있음"), *Name), RunStyle(Name + TEXT(" 위주, 즉시"), Style).FindRef(Name) > 0);

		Style.bOxYear = true;
		const int32 GoldenCount = RunStyle(Name + TEXT(" 위주, 즉시, 소띠"), Style).FindRef(TEXT("Golden"));
		TestTrue(*FString::Printf(TEXT("%s 위주로 황금소가 나올 수 있음"), *Name), GoldenCount > 0);
		TestTrue(*FString::Printf(TEXT("%s 위주 황금소는 절반 미만"), *Name), GoldenCount < BalanceRunCount / 2);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
