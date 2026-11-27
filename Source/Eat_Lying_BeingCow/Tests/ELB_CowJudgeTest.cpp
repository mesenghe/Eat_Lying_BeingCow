// 판정 계산(ELB_CowJudge)을 정해진 숫자 사례로 검증한다. 에디터의 Session Frontend → Automation에서 `EatLyingBeingCow`로 찾아 실행한다.

#include "../ELB_CowJudge.h"
#include "Misc/AutomationTest.h"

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

#endif // WITH_DEV_AUTOMATION_TESTS
