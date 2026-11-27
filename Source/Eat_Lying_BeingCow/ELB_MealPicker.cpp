#include "ELB_MealPicker.h"

namespace
{
	// 배열 전체를 피셔-예이츠로 섞는다.
	template <typename T>
	void ShuffleAll(TArray<T>& Items, FRandomStream& Random)
	{
		for (int32 Index = Items.Num() - 1; Index > 0; --Index)
		{
			Items.Swap(Index, Random.RandRange(0, Index));
		}
	}
}

// 끼니 번호를 섞은 뒤 앞에서부터 보장 끼니로 표시한다.
TArray<bool> ELB_MealPicker::PickGuaranteedMeals(int32 MealCount, int32 GuaranteedMealCount, FRandomStream& Random)
{
	TArray<int32> MealIndices;
	for (int32 Index = 0; Index < MealCount; ++Index)
	{
		MealIndices.Add(Index);
	}
	ShuffleAll(MealIndices, Random);

	TArray<bool> Guaranteed;
	Guaranteed.Init(false, FMath::Max(0, MealCount));
	const int32 Count = FMath::Clamp(GuaranteedMealCount, 0, MealCount);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Guaranteed[MealIndices[Index]] = true;
	}
	return Guaranteed;
}

// 보장 음식 1개를 먼저 고르고, 나머지 자리는 남은 음식에서 겹치지 않게 채운다.
TArray<int32> ELB_MealPicker::PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount,
	TOptional<EELB_CowCategory> GuaranteedCategory, FRandomStream& Random)
{
	TArray<int32> Remaining;
	for (int32 Index = 0; Index < FoodTags.Num(); ++Index)
	{
		Remaining.Add(Index);
	}

	TArray<int32> Picked;
	const int32 Count = FMath::Clamp(PickCount, 0, FoodTags.Num());

	if (GuaranteedCategory.IsSet() && Count > 0)
	{
		TArray<int32> TargetFoods;
		for (const int32 Index : Remaining)
		{
			if (FoodTags[Index].Contains(GuaranteedCategory.GetValue()))
			{
				TargetFoods.Add(Index);
			}
		}

		if (!TargetFoods.IsEmpty())
		{
			const int32 Chosen = TargetFoods[Random.RandRange(0, TargetFoods.Num() - 1)];
			Picked.Add(Chosen);
			Remaining.Remove(Chosen);
		}
	}

	ShuffleAll(Remaining, Random);
	for (int32 Index = 0; Picked.Num() < Count; ++Index)
	{
		Picked.Add(Remaining[Index]);
	}

	ShuffleAll(Picked, Random);
	return Picked;
}
