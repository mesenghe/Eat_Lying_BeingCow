// 플레이 HUD에 넘길 끼니 진행 상태와 결과 카드에 넘길 판정 요약·문구를 조립한다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_CowJudge.h"
#include "ELB_GameTypes.h"

class AELB_DiningTable;
class UDataTable;
struct FELB_MealOrder;

// 플레이 HUD가 읽는 지금 끼니 상태. 계열·점수·소력처럼 결과를 드러내는 값은 넣지 않는다(GDD 6번 진행 피드백 규칙).
struct FELB_MealHudState
{
	enum class EPhase : uint8
	{
		NotStarted,
		Table,
		Eating,
		AfterMeal,
		Lying,
		Finished
	};

	struct FFood
	{
		FText Name;

		// 식탁 자리 순서 번호(1~4).
		int32 SlotNumber = 1;

		// 골랐지만 아직 먹지 않았는지, 이미 먹었는지.
		bool bPicked = false;
		bool bEaten = false;
	};

	EPhase Phase = EPhase::NotStarted;
	int32 MealIndex = 0;
	int32 MealCount = 9;
	int32 MealsPerDay = 3;
	int32 PickedCount = 0;
	int32 FoodsPerMeal = 2;

	// 지금 단계의 남은 시간(초)과 남은 시간 비율(1 → 0).
	float SecondsLeft = 0.0f;
	float TimeFraction = 0.0f;

	// 식후 단계에서 지금 누우면 받는 배율. 버팀 구간이면 버팀 배율.
	float CurrentMultiplier = 1.0f;

	TArray<FFood> Foods;
	int32 CowPartStage = 0;
};

// 이번 결과로 도감 기록이 어떻게 바뀌었는지.
enum class EELB_DexRecordChange : uint8
{
	None,		// 이미 발견했고 최고 순도도 그대로
	NewFound,	// 처음 발견
	NewBest		// 이미 발견했지만 최고 순도를 갱신
};

// 결과 카드에 보여 줄 판정 결과. 모든 문구는 지금 언어다.
struct FELB_ResultSummary
{
	FText ResultName;
	FText Comment;

	// 잡종소처럼 이름이 두 줄인 결과. 카드에서 이름을 작은 글자로 보여 준다.
	bool bTwoLineName = false;

	// 소가 된 결과(소, 잡종소, 황금소)만 순도를 보여 준다.
	bool bShowPurity = false;
	float PurityPercent = 0.0f;

	// 도감 기록 변화와 이 결과의 최고 순도(%).
	EELB_DexRecordChange RecordChange = EELB_DexRecordChange::None;
	float BestPurityPercent = 0.0f;
};

// 게임 모드의 현재 진행 값으로 플레이 HUD 상태를 만들 때 넘기는 입력 묶음.
struct FELB_MealHudInput
{
	FELB_MealHudState::EPhase Phase = FELB_MealHudState::EPhase::NotStarted;
	int32 MealIndex = 0;
	int32 MealCount = 9;
	int32 MealsPerDay = 3;
	int32 FoodsPerMeal = 2;
	int32 CowPartStage = 0;
	float PhaseElapsedSeconds = 0.0f;
	float PhaseLimitSeconds = 0.0f;
	float CurrentMultiplier = 1.0f;
	const UDataTable* FoodTable = nullptr;
	const AELB_DiningTable* DiningTable = nullptr;
	const FELB_MealOrder* MealOrder = nullptr;
	const TArray<FName>* ServedFoodRowNames = nullptr;
};

namespace ELB_RunSummary
{
	// 소 데이터 테이블의 모든 행을 계열 순서대로 정렬해 돌려준다.
	EAT_LYING_BEINGCOW_API TArray<FELB_CowRow> GetSortedCowRows(const UDataTable* CowTable);

	// 계열의 소 이름과 나라(예: "한우 (한국)")를 지금 언어로 돌려준다.
	EAT_LYING_BEINGCOW_API FText GetCowDisplayText(const TArray<FELB_CowRow>& CowRows, EELB_CowCategory Category);

	// 음식 행 이름으로 화면용 음식 이름(지금 언어)을 돌려준다. 이름이 비어 있으면 행 이름으로 대신한다.
	EAT_LYING_BEINGCOW_API FText GetFoodDisplayText(const UDataTable* FoodTable, FName FoodRowName);

	// 판정 결과의 이름(사람 그대로, 반인반소, 잡종소, 황금소, 소 이름과 나라)을 지금 언어로 돌려준다. 잡종소는 두 줄이다.
	EAT_LYING_BEINGCOW_API FText GetResultDisplayText(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult);

	// 판정 결과의 코멘트를 돌려준다. 소 결과는 성별에 맞는 코멘트를 쓰고, 특수 결과는 ST_UI 문구를 쓴다.
	EAT_LYING_BEINGCOW_API FText GetResultComment(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult, EELB_Gender Gender);

	// 결과 카드에 표시할 판정 결과 요약을 조립한다.
	EAT_LYING_BEINGCOW_API FELB_ResultSummary MakeResultSummary(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult,
		EELB_Gender Gender, EELB_DexRecordChange RecordChange, float BestPurityPercent);

	// 플레이 HUD가 매 프레임 표시할 현재 끼니 상태를 조립한다.
	EAT_LYING_BEINGCOW_API FELB_MealHudState MakeMealHudState(const FELB_MealHudInput& Input);

	// 계열별 점수를 로그용 문자열("Korea 15.0, China 5.0")로 만든다.
	EAT_LYING_BEINGCOW_API FString FormatCategoryScores(const FELB_CategoryScores& Scores, bool bIncludeZero);
}
