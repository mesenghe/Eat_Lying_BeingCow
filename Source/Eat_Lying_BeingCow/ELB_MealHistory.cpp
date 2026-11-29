#include "ELB_MealHistory.h"

void FELB_MealHistory::Reset(int32 MealCount)
{
	Meals.Reset();
	Meals.SetNum(MealCount);
	++Version;
}

void FELB_MealHistory::AddFood(int32 MealIndex, FName FoodRowName)
{
	if (Meals.IsValidIndex(MealIndex))
	{
		Meals[MealIndex].FoodRowNames.Add(FoodRowName);
		++Version;
	}
}

void FELB_MealHistory::FinishMeal(int32 MealIndex)
{
	if (Meals.IsValidIndex(MealIndex))
	{
		Meals[MealIndex].bFinished = true;
		++Version;
	}
}
