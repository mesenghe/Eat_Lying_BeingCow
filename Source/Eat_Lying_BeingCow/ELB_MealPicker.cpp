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

TSet<EELB_CowCategory> ELB_MealPicker::PickRunCategories(int32 CategoryCount, TOptional<EELB_CowCategory> Required, FRandomStream& Random)
{
	TArray<EELB_CowCategory> Categories;
	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		Categories.Add(Category);
	}
	ShuffleAll(Categories, Random);

	// 꼭 넣을 계열을 맨 앞으로 옮긴 뒤 앞에서부터 자른다.
	if (Required.IsSet())
	{
		Categories.Remove(Required.GetValue());
		Categories.Insert(Required.GetValue(), 0);
	}
	if (CategoryCount > 0 && CategoryCount < Categories.Num())
	{
		Categories.SetNum(CategoryCount);
	}
	return TSet<EELB_CowCategory>(Categories);
}

bool ELB_MealPicker::IsFoodInRun(const TArray<EELB_CowCategory>& Tags, const TSet<EELB_CowCategory>& RunCategories)
{
	return !Tags.ContainsByPredicate([&RunCategories](EELB_CowCategory Tag) { return !RunCategories.Contains(Tag); });
}

// 음식을 섞어 두면 계열마다 처음 만나는 음식이 곧 무작위로 고른 음식이다.
TArray<int32> ELB_MealPicker::PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount, FRandomStream& Random)
{
	TArray<int32> Shuffled;
	TArray<EELB_CowCategory> Categories;
	for (int32 Index = 0; Index < FoodTags.Num(); ++Index)
	{
		Shuffled.Add(Index);
		for (const EELB_CowCategory Tag : FoodTags[Index])
		{
			Categories.AddUnique(Tag);
		}
	}
	ShuffleAll(Shuffled, Random);
	ShuffleAll(Categories, Random);

	TArray<int32> Picked;
	TSet<EELB_CowCategory> UsedCategories;
	const int32 Count = FMath::Clamp(PickCount, 0, FoodTags.Num());
	for (int32 CategoryIndex = 0; CategoryIndex < Categories.Num() && Picked.Num() < Count; ++CategoryIndex)
	{
		const EELB_CowCategory Category = Categories[CategoryIndex];
		const int32* FoodIndex = UsedCategories.Contains(Category) ? nullptr : Shuffled.FindByPredicate([&](int32 Index)
		{
			return FoodTags[Index].Contains(Category)
				&& !FoodTags[Index].ContainsByPredicate([&UsedCategories](EELB_CowCategory Tag) { return UsedCategories.Contains(Tag); });
		});
		if (FoodIndex != nullptr)
		{
			Picked.Add(*FoodIndex);
			UsedCategories.Append(FoodTags[*FoodIndex]);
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
