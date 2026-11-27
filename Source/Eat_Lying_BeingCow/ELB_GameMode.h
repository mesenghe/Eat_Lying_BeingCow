// 3일 × 3끼의 진행 순서와 끼니 안의 단계(식탁, 식후, 누움)를 관리하고, 끼니 음식 출제와 점수 누적, 9끼 뒤 판정 호출을 맡는다. 계산 자체는 ELB_CowJudge가 한다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_CowJudge.h"
#include "ELB_GameTypes.h"
#include "GameFramework/GameModeBase.h"
#include "ELB_GameMode.generated.h"

class AELB_DiningTable;
class UDataTable;

// BP_ELB_GameMode의 부모 클래스. 데이터 테이블, 시간 값, 배율 구간, 판정 기준값은 Blueprint의 Class Defaults에서 지정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	// 매 프레임 끼니 타이머를 진행하도록 Tick을 켜고 GDD 시작값으로 배율 구간을 채운다.
	AELB_GameMode();

	// 끼니 단계별 제한 시간을 확인하고 진행 정보를 화면에 표시한다.
	virtual void Tick(float DeltaSeconds) override;

	// 식탁 대기 중이고 아직 2개를 다 먹지 않았으면 그 음식을 먹는다. 먹었으면 true.
	bool TryEatFood(AELB_DiningTable& Table, int32 SlotIndex);

	// 식후 타이머가 흐르는 중이면 지금 경과 시간으로 배율을 확정하고 눕는다. 누웠으면 true.
	bool TryLieDown();

protected:
	// 데이터 테이블과 식탁을 확인하고 첫 끼니를 시작한다.
	virtual void BeginPlay() override;

private:
	// 한 끼니 안의 진행 단계.
	enum class EMealPhase : uint8
	{
		Table,		// 식탁에 음식이 놓여 있고 2개를 고르는 중
		AfterMeal,	// 2개를 다 먹고 식후 타이머가 흐르는 중
		Lying,		// 누워서 다음 끼니까지 빨리감기 중
		Finished	// 9끼가 모두 끝나고 판정이 나옴
	};

	static constexpr int32 DayCount = 3;
	static constexpr int32 MealsPerDay = 3;
	static constexpr int32 FoodsPerMeal = 2;

	// 데이터 테이블이 지정되어 있고 행 구조가 맞는지 확인한다. 문제가 있으면 로그를 남기고 false.
	bool ValidateDataTables() const;

	// 해당 번호의 끼니를 시작하고 음식을 뽑는다. 마지막 끼니를 넘으면 판정한다.
	void StartMeal(int32 NewMealIndex);

	// 음식 데이터에서 겹치지 않게 식탁 자리 수만큼 무작위로 뽑는다.
	void PickFoodsForMeal();

	// 음식 하나를 먹은 것으로 처리하고, 2개째면 식후 타이머를 시작한다.
	void EatFood(int32 SlotIndex, bool bEatenAutomatically);

	// 식탁 제한 시간이 끝났을 때 남은 개수만큼 무작위로 먹는다.
	void EatRemainingFoodsAtRandom();

	// 확정된 배율로 먹은 음식 점수를 쌓고 누움 단계 또는 다음 끼니로 넘어간다.
	void FinishMeal(float Multiplier, bool bHeldOut);

	// 9끼 점수로 판정하고 결과를 로그에 남긴다.
	void JudgeFinalResult();

	// 음식 행 이름으로 음식 데이터를 찾는다. 없으면 nullptr.
	const FELB_FoodRow* FindFood(FName FoodRowName) const;

	// 음식 행 이름으로 화면·로그용 음식 이름을 돌려준다.
	FString GetFoodDisplayName(FName FoodRowName) const;

	// 판정 결과의 이름(사람 그대로, 반인반소, 소 이름과 나라)을 돌려준다.
	FString GetResultDisplayName() const;

	// 계열별 점수를 "Korea 15.0, China 5.0" 형태로 만든다. 점수가 0인 계열은 includeZero가 false면 뺀다.
	static FString FormatCategoryScores(const FELB_CategoryScores& Scores, bool bIncludeZero);

	// 로그용 끼니 이름(예: "1일차 아침")을 돌려준다.
	FString GetMealLabel() const;

	// 현재 일차·끼니·단계·남은 시간·배율·식탁 음식 또는 판정 결과를 화면 왼쪽 위에 임시 텍스트로 표시한다.
	void ShowDebugStatus() const;

	// 음식 데이터 테이블. 행 구조는 ELB_FoodRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> FoodTable;

	// 소 데이터 테이블. 행 구조는 ELB_CowRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> CowTable;

	// 음식이 놓인 뒤 2개를 고를 수 있는 최대 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.1"))
	float TableTimeLimit = 8.0f;

	// 2개를 먹은 뒤 눕지 않고 버틸 수 있는 최대 시간(초). 넘기면 버팀으로 처리한다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.1"))
	float AfterMealTimeLimit = 10.0f;

	// 누운 뒤 다음 끼니가 시작될 때까지의 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float LyingFastForwardTime = 3.0f;

	// 식후 경과 시간 구간별 눕기 배율. 짧은 구간부터 순서대로 둔다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal")
	TArray<FELB_LieDownTier> LieDownTiers;

	// 끝까지 눕지 않은 끼니(버팀)에 적용하는 배율.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float HoldOutMultiplier = 0.3f;

	// 이 소력 이상이면 반인반소.
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0"))
	float HalfCowMinPower = 100.0f;

	// 이 소력 이상이면 완전한 소.
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0"))
	float CowMinPower = 200.0f;

	// 음식을 올려 둘 맵의 식탁.
	UPROPERTY(Transient)
	TObjectPtr<AELB_DiningTable> DiningTable;

	EMealPhase Phase = EMealPhase::Finished;

	// 0부터 시작하는 끼니 번호. 0~2는 1일차, 3~5는 2일차, 6~8은 3일차.
	int32 MealIndex = 0;

	// 현재 단계가 시작된 뒤 흐른 시간(초).
	float PhaseElapsedSeconds = 0.0f;

	// 이번 끼니에 식탁 자리마다 놓인 음식의 행 이름. 인덱스가 음식 자리 번호다.
	TArray<FName> ServedFoodRowNames;

	// 이번 끼니에 먹은 음식의 행 이름.
	TArray<FName> EatenFoodRowNames;

	// 지금까지 쌓인 계열 점수. 플레이 중 화면에는 보이지 않는다.
	FELB_CategoryScores CategoryScores;

	// 9끼가 끝난 뒤의 판정 결과. Finished 단계에서만 의미가 있다.
	FELB_JudgeResult FinalResult;
};
