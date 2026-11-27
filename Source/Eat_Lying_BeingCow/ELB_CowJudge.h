// 눕기 배율, 계열 점수 누적(프로필 보정 포함), 진행 중 소 부위 단계, 소력·순도·결과 판정을 숫자만으로 계산한다. 월드나 액터에 의존하지 않아 자동 테스트로 검증할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"

// 9끼가 끝난 뒤의 판정 결과 종류.
enum class EELB_JudgeOutcome : uint8
{
	Human,		// 소력 부족, 사람 그대로
	HalfCow,	// 소력 중간 구간, 반인반소
	Cow,		// 소력 충분, 1위 계열의 소
	Hybrid,		// 소력 충분하지만 1위와 2위가 비슷함, 두 소의 잡종소
	Golden		// 소띠 + 목표 소 달성 + 9끼 모두 즉시 누움, 황금소(최우선)
};

// 판정 구간의 기준값.
struct FELB_JudgeThresholds
{
	// 이 값 이상이면 반인반소.
	float HalfCowMinPower = 100.0f;

	// 이 값 이상이면 완전한 소.
	float CowMinPower = 200.0f;

	// (1위 − 2위)가 1위 점수의 이 비율보다 작으면 잡종소.
	float HybridGapRatio = 0.15f;
};

// 황금소 조건을 판단하는 데 필요한 판 정보.
struct FELB_GoldenCheck
{
	// 플레이어가 소띠인지.
	bool bOxYear = false;

	// 목표 소의 계열. 비어 있으면 황금소가 될 수 없다.
	TOptional<EELB_CowCategory> TargetCategory;

	// 9끼 모두 "즉시" 구간에 누웠는지.
	bool bAllMealsImmediate = false;
};

// 판정 계산의 결과.
struct FELB_JudgeResult
{
	EELB_JudgeOutcome Outcome = EELB_JudgeOutcome::Human;

	// 점수가 가장 높은 계열. 동점이면 계열 목록 순서가 앞선 쪽.
	EELB_CowCategory TopCategory = EELB_CowCategory::Dairy;

	// 두 번째로 높은 계열. 잡종소의 두 번째 소다.
	EELB_CowCategory SecondCategory = EELB_CowCategory::Dairy;

	// 모든 계열 점수의 합.
	float CowPower = 0.0f;

	// 1위 계열 점수 ÷ 소력 × 100. 소력이 0이면 0.
	float PurityPercent = 0.0f;
};

// 계열별 누적 점수. 한 번도 점수를 받지 않은 계열은 항목이 없을 수 있다.
using FELB_CategoryScores = TMap<EELB_CowCategory, float>;

// 프로필로 정해지는 점수 보정(GDD 7번 `기본점수 × 눕기 배율 × 행운 보정 × 띠 보정`).
struct FELB_ScoreBonus
{
	// 행운 보정이 붙는 계열. 비어 있으면 행운 보정 없음.
	TOptional<EELB_CowCategory> LuckyCategory;

	// 행운 계열 태그 몫에만 곱하는 값.
	float LuckyMultiplier = 1.0f;

	// 모든 태그 몫에 곱하는 값(소띠 보정).
	float GlobalMultiplier = 1.0f;
};

namespace ELB_CowJudge
{
	// 식후 경과 시간이 처음 들어가는 구간의 배율을 돌려준다. 모든 구간을 넘으면 버팀 배율이다.
	EAT_LYING_BEINGCOW_API float GetLieDownMultiplier(const TArray<FELB_LieDownTier>& Tiers, float HoldOutMultiplier, float SecondsAfterMeal);

	// 음식 하나의 점수(기본점수 × 배율)를 태그 수로 나눠 각 태그 계열에 더한다. 보정이 있으면 태그 몫마다 곱한다.
	EAT_LYING_BEINGCOW_API void AddFoodScore(FELB_CategoryScores& InOutScores, const TArray<EELB_CowCategory>& Tags, float BaseScore, float Multiplier,
		const FELB_ScoreBonus& Bonus = FELB_ScoreBonus());

	// 계열 점수로 소력, 1·2위 계열, 순도, 결과 종류를 판정한다. 황금소 → 잡종소 → 소 → 반인반소 → 사람 순서로 확인한다.
	EAT_LYING_BEINGCOW_API FELB_JudgeResult Judge(const FELB_CategoryScores& Scores, const FELB_JudgeThresholds& Thresholds,
		const FELB_GoldenCheck& Golden = FELB_GoldenCheck());

	// 모든 계열 점수의 합(소력).
	EAT_LYING_BEINGCOW_API float GetCowPower(const FELB_CategoryScores& Scores);

	// 진행 중 소력으로 중립 소 부위가 몇 개 돋아났는지. 기준값 중 소력 이하인 것의 개수다.
	EAT_LYING_BEINGCOW_API int32 GetCowPartStage(const TArray<float>& PartThresholds, float CowPower);

	// 판정 결과가 목표 소를 달성했는지. 목표 계열의 소이거나 황금소면 달성이다. 잡종소는 다른 결과로 본다.
	EAT_LYING_BEINGCOW_API bool IsTargetAchieved(const FELB_JudgeResult& Result, EELB_CowCategory TargetCategory);
}
