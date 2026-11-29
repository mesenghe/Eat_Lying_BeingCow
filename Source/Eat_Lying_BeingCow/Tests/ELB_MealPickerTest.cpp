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

	FRandomStream Random(3);
	TestEqual(TEXT("음식이 자리보다 적으면 있는 만큼만"), ELB_MealPicker::PickFoods({ { EELB_CowCategory::Korea }, { EELB_CowCategory::Japan } }, 4, Random).Num(), 2);

	TArray<TArray<EELB_CowCategory>> SameCategory;
	SameCategory.Init({ EELB_CowCategory::Korea }, 5);
	const TArray<int32> Filled = ELB_MealPicker::PickFoods(SameCategory, 4, Random);
	TestTrue(TEXT("같은 계열뿐이어도 겹치지 않게 4개를 채움"), Filled.Num() == 4 && !HasDuplicate(Filled));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
