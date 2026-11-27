// 게임 전체가 함께 쓰는 데이터 형식(소 계열 목록, 음식·소 데이터 테이블의 행 구조, 눕기 배율 구간)을 정의한다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/EnumRange.h"
#include "ELB_GameTypes.generated.h"

// 음식 태그이자 결과 소를 정하는 계열. GDD 8번 `소 도감`의 1차 계열 8개다.
// CSV에서는 이 이름(Dairy, Korea 등)으로 적는다.
UENUM(BlueprintType)
enum class EELB_CowCategory : uint8
{
	Dairy,
	Korea,
	Japan,
	USA,
	UK,
	India,
	China,
	Italy,
	Count UMETA(Hidden)
};

// 판정에서 모든 계열을 정해진 순서로 돌 수 있게 한다. 동점이면 이 순서가 앞선 계열이 이긴다.
ENUM_RANGE_BY_COUNT(EELB_CowCategory, EELB_CowCategory::Count);

// 음식 데이터 테이블(DT_Foods)의 한 행. 행 이름은 음식 ID로 쓴다.
USTRUCT(BlueprintType)
struct FELB_FoodRow : public FTableRowBase
{
	GENERATED_BODY()

	// 화면에 보이는 음식 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	FText DisplayName;

	// 이 음식을 먹으면 점수가 쌓이는 계열 1~2개. 화면에는 보이지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	TArray<EELB_CowCategory> Tags;

	// 태그 전체에 나눠 줄 기본점수. 태그가 2개면 반씩 받는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food", meta = (ClampMin = "0.0"))
	float BaseScore = 10.0f;
};

// 소 데이터 테이블(DT_Cows)의 한 행. 계열마다 한 행을 둔다.
USTRUCT(BlueprintType)
struct FELB_CowRow : public FTableRowBase
{
	GENERATED_BODY()

	// 이 소가 대표하는 계열.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	EELB_CowCategory Category = EELB_CowCategory::Dairy;

	// 결과에 보이는 소 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText CowName;

	// 결과에 보이는 나라·지역 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText Country;
};

// 식후 경과 시간이 MaxSecondsAfterMeal 미만일 때 적용하는 눕기 배율 한 구간.
USTRUCT()
struct FELB_LieDownTier
{
	GENERATED_BODY()

	FELB_LieDownTier() = default;

	FELB_LieDownTier(float InMaxSecondsAfterMeal, float InMultiplier)
		: MaxSecondsAfterMeal(InMaxSecondsAfterMeal)
		, Multiplier(InMultiplier)
	{
	}

	// 이 구간이 끝나는 식후 경과 시간(초).
	UPROPERTY(EditAnywhere, Category = "Meal")
	float MaxSecondsAfterMeal = 0.0f;

	// 이 구간에 누웠을 때 확정되는 배율.
	UPROPERTY(EditAnywhere, Category = "Meal")
	float Multiplier = 1.0f;
};
