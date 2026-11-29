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

// 섞은 순서대로 보며 계열이 겹치지 않는 음식을 먼저 담는다.
TArray<int32> ELB_MealPicker::PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount, FRandomStream& Random)
{
	TArray<int32> Shuffled;
	for (int32 Index = 0; Index < FoodTags.Num(); ++Index)
	{
		Shuffled.Add(Index);
	}
	ShuffleAll(Shuffled, Random);

	TArray<int32> Picked;
	TSet<EELB_CowCategory> UsedCategories;
	const int32 Count = FMath::Clamp(PickCount, 0, FoodTags.Num());
	for (int32 Index = 0; Index < Shuffled.Num() && Picked.Num() < Count; ++Index)
	{
		const TArray<EELB_CowCategory>& Tags = FoodTags[Shuffled[Index]];
		if (!Tags.ContainsByPredicate([&UsedCategories](EELB_CowCategory Tag) { return UsedCategories.Contains(Tag); }))
		{
			Picked.Add(Shuffled[Index]);
			UsedCategories.Append(Tags);
		}
	}

	// 서로 다른 계열만으로 자리를 다 못 채우면 남은 음식으로 채운다.
	for (int32 Index = 0; Index < Shuffled.Num() && Picked.Num() < Count; ++Index)
	{
		Picked.AddUnique(Shuffled[Index]);
	}

	ShuffleAll(Picked, Random);
	return Picked;
}
