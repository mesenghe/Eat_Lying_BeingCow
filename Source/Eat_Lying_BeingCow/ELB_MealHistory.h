// 한 판 동안 끼니마다 먹은 음식을 순서대로 기억한다. 점수나 계열 합계는 다루지 않는다.

#pragma once

#include "CoreMinimal.h"

struct EAT_LYING_BEINGCOW_API FELB_MealHistory
{
	struct FMeal
	{
		// 먹은 순서대로의 음식 행 이름.
		TArray<FName> FoodRowNames;

		// 끼니가 끝났는지. 끝났는데 음식이 없으면 안 먹고 잔 끼니다.
		bool bFinished = false;
	};

	// 기록을 비우고 끼니 수만큼 자리를 만든다.
	void Reset(int32 MealCount);

	// 그 끼니에 음식을 먹은 것으로 적는다.
	void AddFood(int32 MealIndex, FName FoodRowName);

	// 그 끼니가 끝난 것으로 적는다.
	void FinishMeal(int32 MealIndex);

	const TArray<FMeal>& GetMeals() const { return Meals; }

	// 내용이 바뀔 때마다 커진다. 화면이 다시 그릴 때를 안다.
	int32 GetVersion() const { return Version; }

private:
	TArray<FMeal> Meals;
	int32 Version = 0;
};
