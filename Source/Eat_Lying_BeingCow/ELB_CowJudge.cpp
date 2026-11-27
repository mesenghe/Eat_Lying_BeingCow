#include "ELB_CowJudge.h"

// 짧은 구간부터 확인한다. 구간 경계값(예: 정확히 2초)은 다음 구간으로 본다.
float ELB_CowJudge::GetLieDownMultiplier(const TArray<FELB_LieDownTier>& Tiers, float HoldOutMultiplier, float SecondsAfterMeal)
{
	for (const FELB_LieDownTier& Tier : Tiers)
	{
		if (SecondsAfterMeal < Tier.MaxSecondsAfterMeal)
		{
			return Tier.Multiplier;
		}
	}
	return HoldOutMultiplier;
}

// 태그가 2개인 혼합 음식은 계열마다 반점만 받는다(GDD 7번 점수 규칙). 행운 보정은 행운 계열 몫에만 붙는다.
void ELB_CowJudge::AddFoodScore(FELB_CategoryScores& InOutScores, const TArray<EELB_CowCategory>& Tags, float BaseScore, float Multiplier,
	const FELB_ScoreBonus& Bonus)
{
	if (Tags.IsEmpty())
	{
		return;
	}

	const float ScorePerTag = BaseScore * Multiplier * Bonus.GlobalMultiplier / Tags.Num();
	for (const EELB_CowCategory Tag : Tags)
	{
		const bool bLucky = Bonus.LuckyCategory.IsSet() && Bonus.LuckyCategory.GetValue() == Tag;
		InOutScores.FindOrAdd(Tag) += bLucky ? ScorePerTag * Bonus.LuckyMultiplier : ScorePerTag;
	}
}

// 계열 목록 순서대로 돌며 합계와 1위를 구한다. 순서가 고정이라 같은 점수면 항상 같은 결과가 나온다.
FELB_JudgeResult ELB_CowJudge::Judge(const FELB_CategoryScores& Scores, const FELB_JudgeThresholds& Thresholds)
{
	FELB_JudgeResult Result;
	float TopScore = -1.0f;

	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		const float Score = Scores.FindRef(Category);
		Result.CowPower += Score;
		if (Score > TopScore)
		{
			TopScore = Score;
			Result.TopCategory = Category;
		}
	}

	Result.PurityPercent = Result.CowPower > 0.0f ? TopScore / Result.CowPower * 100.0f : 0.0f;

	if (Result.CowPower >= Thresholds.CowMinPower)
	{
		Result.Outcome = EELB_JudgeOutcome::Cow;
	}
	else if (Result.CowPower >= Thresholds.HalfCowMinPower)
	{
		Result.Outcome = EELB_JudgeOutcome::HalfCow;
	}
	else
	{
		Result.Outcome = EELB_JudgeOutcome::Human;
	}

	return Result;
}
