// 출제 규칙(ELB_MealPicker)을 정해진 난수 씨앗으로 여러 번 돌려 검증한다. 에디터의 Session Frontend → Automation에서 `EatLyingBeingCow`로 찾아 실행한다.

#include "../ELB_MealPicker.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// 1차 음식처럼 한국 계열 음식이 적은 목록(10개 중 2개만 한국 태그).
	TArray<TArray<EELB_CowCategory>> MakeFoodTags()
	{
		using C = EELB_CowCategory;
		return {
			{ C::Dairy }, { C::Japan }, { C::USA }, { C::UK }, { C::India },
			{ C::China }, { C::Italy }, { C::Korea, C::China }, { C::Korea }, { C::Italy, C::Dairy },
		};
	}

	bool HasDuplicate(const TArray<int32>& Indices)
	{
		TSet<int32> Seen;
		for (const int32 Index : Indices)
		{
			bool bAlreadySeen = false;
			Seen.Add(Index, &bAlreadySeen);
			if (bAlreadySeen)
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealPickerPickFoodsTest, "EatLyingBeingCow.MealPicker.PickFoods",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 같은 음식이 겹치지 않고, 가능한 한 서로 다른 계열로 나오며, 음식이 모자라도 채우는지 확인한다.
bool FELB_MealPickerPickFoodsTest::RunTest(const FString& Parameters)
{
	const TArray<TArray<EELB_CowCategory>> FoodTags = MakeFoodTags();
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<int32> Picked = ELB_MealPicker::PickFoods(FoodTags, 4, Random);
		if (Picked.Num() != 4 || HasDuplicate(Picked))
		{
			AddError(FString::Printf(TEXT("씨앗 %d: 개수가 4가 아니거나 같은 음식이 겹침"), Seed));
			continue;
		}

		TSet<EELB_CowCategory> Seen;
		for (const int32 FoodIndex : Picked)
		{
			for (const EELB_CowCategory Tag : FoodTags[FoodIndex])
			{
				bool bAlreadySeen = false;
				Seen.Add(Tag, &bAlreadySeen);
				if (bAlreadySeen)
				{
					AddError(FString::Printf(TEXT("씨앗 %d: 계열이 겹침"), Seed));
				}
			}
		}
	}

	// 음식이 많은 계열(한국 6종)과 하나뿐인 계열이 비슷하게 나온다.
	TArray<TArray<EELB_CowCategory>> UnevenTags;
	UnevenTags.Init({ EELB_CowCategory::Korea }, 6);
	for (const EELB_CowCategory Category : { EELB_CowCategory::Japan, EELB_CowCategory::USA, EELB_CowCategory::UK, EELB_CowCategory::India, EELB_CowCategory::China, EELB_CowCategory::Italy, EELB_CowCategory::Dairy })
	{
		UnevenTags.Add({ Category });
	}
	int32 KoreaMeals = 0;
	for (int32 Seed = 1; Seed <= 1000; ++Seed)
	{
		FRandomStream MealRandom(Seed);
		KoreaMeals += ELB_MealPicker::PickFoods(UnevenTags, 4, MealRandom).ContainsByPredicate([](int32 Index) { return Index < 6; }) ? 1 : 0;
	}
	TestTrue(*FString::Printf(TEXT("음식이 많은 계열도 절반쯤만 나옴(%d/1000)"), KoreaMeals), KoreaMeals > 430 && KoreaMeals < 570);

	FRandomStream Random(3);
	TestEqual(TEXT("음식이 자리보다 적으면 있는 만큼만"), ELB_MealPicker::PickFoods({ { EELB_CowCategory::Korea }, { EELB_CowCategory::Japan } }, 4, Random).Num(), 2);

	TArray<TArray<EELB_CowCategory>> SameCategory;
	SameCategory.Init({ EELB_CowCategory::Korea }, 5);
	const TArray<int32> Filled = ELB_MealPicker::PickFoods(SameCategory, 4, Random);
	TestTrue(TEXT("같은 계열뿐이어도 겹치지 않게 4개를 채움"), Filled.Num() == 4 && !HasDuplicate(Filled));
	return true;
}

// 판 계열의 개수와 행운 계열 포함, 혼합 음식 거르기를 확인한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealPickerRunCategoriesTest, "EatLyingBeingCow.MealPicker.RunCategories",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_MealPickerRunCategoriesTest::RunTest(const FString& Parameters)
{
	const int32 AllCount = static_cast<int32>(EELB_CowCategory::Count);
	TSet<EELB_CowCategory> SeenCategories;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		FRandomStream Random(Seed);
		const TSet<EELB_CowCategory> Categories = ELB_MealPicker::PickRunCategories(8, EELB_CowCategory::Himalaya, Random);
		if (Categories.Num() != 8 || !Categories.Contains(EELB_CowCategory::Himalaya))
		{
			AddError(FString::Printf(TEXT("씨앗 %d: 계열이 8개가 아니거나 행운 계열이 빠짐"), Seed));
		}
		SeenCategories.Append(Categories);
	}
	TestEqual(TEXT("여러 판이면 모든 계열이 나옴"), SeenCategories.Num(), AllCount);

	FRandomStream Random(7);
	TestEqual(TEXT("행운 계열이 없어도 8개"), ELB_MealPicker::PickRunCategories(8, TOptional<EELB_CowCategory>(), Random).Num(), 8);
	TestEqual(TEXT("0이면 모든 계열"), ELB_MealPicker::PickRunCategories(0, TOptional<EELB_CowCategory>(), Random).Num(), AllCount);
	TestEqual(TEXT("전체보다 많으면 모든 계열"), ELB_MealPicker::PickRunCategories(99, TOptional<EELB_CowCategory>(), Random).Num(), AllCount);

	const TSet<EELB_CowCategory> RunCategories = { EELB_CowCategory::Korea, EELB_CowCategory::China };
	TestTrue(TEXT("두 계열이 모두 있는 혼합 음식"), ELB_MealPicker::IsFoodInRun({ EELB_CowCategory::Korea, EELB_CowCategory::China }, RunCategories));
	TestFalse(TEXT("한 계열이 빠진 혼합 음식"), ELB_MealPicker::IsFoodInRun({ EELB_CowCategory::Korea, EELB_CowCategory::Japan }, RunCategories));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
