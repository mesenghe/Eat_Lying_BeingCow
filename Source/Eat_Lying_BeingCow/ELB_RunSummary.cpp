#include "ELB_RunSummary.h"

#include "ELB_DiningTable.h"
#include "ELB_MealOrder.h"
#include "Engine/DataTable.h"

namespace
{
	// 계열 enum 값을 영어 이름 문자열로 바꾼다.
	FString GetCategoryEnumName(EELB_CowCategory Category)
	{
		return StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
	}
}

namespace ELB_RunSummary
{
	// 소 데이터 테이블의 모든 행을 읽어 계열 순서로 정렬한다.
	TArray<FELB_CowRow> GetSortedCowRows(const UDataTable* CowTable)
	{
		TArray<FELB_CowRow> Cows;
		if (CowTable != nullptr)
		{
			for (const TPair<FName, uint8*>& RowPair : CowTable->GetRowMap())
			{
				Cows.Add(*reinterpret_cast<const FELB_CowRow*>(RowPair.Value));
			}
		}
		Cows.Sort([](const FELB_CowRow& A, const FELB_CowRow& B) { return A.Category < B.Category; });
		return Cows;
	}

	// 소 데이터에서 해당 계열의 소를 찾아 나라 이름과 함께 묶는다. 데이터가 없으면 계열 이름으로 대신한다.
	FText GetCowDisplayText(const TArray<FELB_CowRow>& CowRows, EELB_CowCategory Category)
	{
		for (const FELB_CowRow& Cow : CowRows)
		{
			if (Cow.Category == Category)
			{
				return FText::Format(FText::FromStringTable(TEXT("ST_UI"), TEXT("CowWithCountry")), Cow.CowName, Cow.Country);
			}
		}
		return FText::FromString(GetCategoryEnumName(Category));
	}

	// 음식 테이블에서 행을 찾아 화면용 이름을 돌려준다.
	FText GetFoodDisplayText(const UDataTable* FoodTable, FName FoodRowName)
	{
		const FELB_FoodRow* Food = FoodTable != nullptr
			? FoodTable->FindRow<FELB_FoodRow>(FoodRowName, TEXT("ELB_RunSummary::GetFoodDisplayText"), false)
			: nullptr;
		return Food != nullptr && !Food->DisplayName.IsEmpty() ? Food->DisplayName : FText::FromName(FoodRowName);
	}

	// 결과 종류에 맞춰 ST_UI 문구 테이블과 소 데이터를 조합해 결과 이름을 만든다.
	FText GetResultDisplayText(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult)
	{
		switch (FinalResult.Outcome)
		{
		case EELB_JudgeOutcome::Human:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Result_Human"));

		case EELB_JudgeOutcome::HalfCow:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Result_HalfCow"));

		case EELB_JudgeOutcome::Hybrid:
			// 두 이름을 한 줄에 쓰면 카드 너비를 넘어 단어 중간에서 끊기므로 이름마다 한 줄씩 쓴다.
			return FText::Format(INVTEXT("{0}\n{1}"), GetCowDisplayText(CowRows, FinalResult.TopCategory),
				FText::Format(FText::FromStringTable(TEXT("ST_UI"), TEXT("Result_Hybrid")), GetCowDisplayText(CowRows, FinalResult.SecondCategory)));

		case EELB_JudgeOutcome::Golden:
			return FText::Format(FText::FromStringTable(TEXT("ST_UI"), TEXT("Result_Golden")),
				GetCowDisplayText(CowRows, FinalResult.TopCategory));

		case EELB_JudgeOutcome::Cow:
			break;
		}

		return GetCowDisplayText(CowRows, FinalResult.TopCategory);
	}

	// 소 결과의 코멘트는 성별에 따라 다를 수 있다(GDD 7번: 성별은 결과 이름과 연출에만 씀).
	FText GetResultComment(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult, EELB_Gender Gender)
	{
		switch (FinalResult.Outcome)
		{
		case EELB_JudgeOutcome::Human:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Comment_Human"));
		case EELB_JudgeOutcome::HalfCow:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Comment_HalfCow"));
		case EELB_JudgeOutcome::Hybrid:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Comment_Hybrid"));
		case EELB_JudgeOutcome::Golden:
			return FText::FromStringTable(TEXT("ST_UI"), TEXT("Comment_Golden"));
		case EELB_JudgeOutcome::Cow:
			break;
		}

		for (const FELB_CowRow& Cow : CowRows)
		{
			if (Cow.Category == FinalResult.TopCategory)
			{
				const bool bUseMaleComment = Gender == EELB_Gender::Male && !Cow.MaleComment.IsEmpty();
				return bUseMaleComment ? Cow.MaleComment : Cow.Comment;
			}
		}
		return FText::GetEmpty();
	}

	// 결과 카드가 필요로 하는 이름·코멘트·순도·도감 기록 변화를 한 구조체로 묶는다.
	FELB_ResultSummary MakeResultSummary(const TArray<FELB_CowRow>& CowRows, const FELB_JudgeResult& FinalResult,
		EELB_Gender Gender, EELB_DexRecordChange RecordChange, float BestPurityPercent)
	{
		FELB_ResultSummary Summary;
		Summary.ResultName = GetResultDisplayText(CowRows, FinalResult);
		Summary.bTwoLineName = FinalResult.Outcome == EELB_JudgeOutcome::Hybrid;
		Summary.Comment = GetResultComment(CowRows, FinalResult, Gender);
		Summary.bShowPurity = FinalResult.Outcome == EELB_JudgeOutcome::Cow || FinalResult.Outcome == EELB_JudgeOutcome::Hybrid
			|| FinalResult.Outcome == EELB_JudgeOutcome::Golden;
		Summary.PurityPercent = FinalResult.PurityPercent;
		Summary.RecordChange = RecordChange;
		Summary.BestPurityPercent = BestPurityPercent;
		return Summary;
	}

	// 단계별 남은 시간 비율과 식탁 자리별 음식 상태를 묶어 플레이 HUD 상태를 만든다. 계열·점수는 넣지 않는다.
	FELB_MealHudState MakeMealHudState(const FELB_MealHudInput& Input)
	{
		FELB_MealHudState State;
		State.Phase = Input.Phase;
		State.MealIndex = Input.MealIndex;
		State.MealCount = Input.MealCount;
		State.MealsPerDay = Input.MealsPerDay;
		State.PickedCount = Input.MealOrder != nullptr ? Input.MealOrder->GetPickedCount() : 0;
		State.FoodsPerMeal = Input.FoodsPerMeal;
		State.CowPartStage = Input.CowPartStage;
		State.CurrentMultiplier = Input.CurrentMultiplier;

		if (Input.PhaseLimitSeconds > 0.0f)
		{
			State.SecondsLeft = FMath::Max(0.0f, Input.PhaseLimitSeconds - Input.PhaseElapsedSeconds);
			State.TimeFraction = State.SecondsLeft / Input.PhaseLimitSeconds;
		}

		if (Input.DiningTable != nullptr && Input.ServedFoodRowNames != nullptr
			&& State.Phase != FELB_MealHudState::EPhase::Finished)
		{
			for (int32 SlotIndex = 0; SlotIndex < Input.ServedFoodRowNames->Num(); ++SlotIndex)
			{
				FELB_MealHudState::FFood& Food = State.Foods.AddDefaulted_GetRef();
				Food.Name = GetFoodDisplayText(Input.FoodTable, (*Input.ServedFoodRowNames)[SlotIndex]);
				Food.SlotNumber = SlotIndex + 1;
				Food.bEaten = !Input.DiningTable->IsFoodServed(SlotIndex);
				Food.bPicked = !Food.bEaten && Input.MealOrder != nullptr && Input.MealOrder->IsPicked(SlotIndex);
			}
		}

		return State;
	}

	// 계열 목록 순서대로 적어 로그를 읽기 쉽게 한다.
	FString FormatCategoryScores(const FELB_CategoryScores& Scores, bool bIncludeZero)
	{
		TArray<FString> Parts;
		for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
		{
			const float Score = Scores.FindRef(Category);
			if (bIncludeZero || Score > 0.0f)
			{
				Parts.Add(FString::Printf(TEXT("%s %.1f"), *GetCategoryEnumName(Category), Score));
			}
		}
		return Parts.IsEmpty() ? TEXT("없음") : FString::Join(Parts, TEXT(", "));
	}
}
