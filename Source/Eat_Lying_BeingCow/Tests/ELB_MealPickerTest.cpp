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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealPickerGuaranteedMealsTest, "EatLyingBeingCow.MealPicker.GuaranteedMeals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 9끼 중 정확히 7끼가 보장 끼니로 정해지는지 여러 씨앗으로 확인한다.
bool FELB_MealPickerGuaranteedMealsTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<bool> Guaranteed = ELB_MealPicker::PickGuaranteedMeals(9, 7, Random);
		int32 Count = 0;
		for (const bool bGuaranteed : Guaranteed)
		{
			Count += bGuaranteed ? 1 : 0;
		}
		if (Guaranteed.Num() != 9 || Count != 7)
		{
			AddError(FString::Printf(TEXT("씨앗 %d: 끼니 %d개 중 보장 %d개"), Seed, Guaranteed.Num(), Count));
		}
	}

	FRandomStream Random(7);
	TestEqual(TEXT("보장 수가 끼니 수보다 많으면 전부 보장"), ELB_MealPicker::PickGuaranteedMeals(3, 5, Random).FilterByPredicate([](bool b) { return b; }).Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealPickerPickFoodsTest, "EatLyingBeingCow.MealPicker.PickFoods",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 보장 끼니에는 항상 목표 계열 음식이 들어가고, 어떤 경우에도 같은 음식이 겹치지 않는지 확인한다.
bool FELB_MealPickerPickFoodsTest::RunTest(const FString& Parameters)
{
	const TArray<TArray<EELB_CowCategory>> FoodTags = MakeFoodTags();
	TArray<int32> TargetPositionCounts;
	TargetPositionCounts.Init(0, 4);

	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<int32> Guaranteed = ELB_MealPicker::PickFoods(FoodTags, 4, EELB_CowCategory::Korea, Random);
		const TArray<int32> Plain = ELB_MealPicker::PickFoods(FoodTags, 4, TOptional<EELB_CowCategory>(), Random);

		if (Guaranteed.Num() != 4 || Plain.Num() != 4 || HasDuplicate(Guaranteed) || HasDuplicate(Plain))
		{
			AddError(FString::Printf(TEXT("씨앗 %d: 개수가 4가 아니거나 같은 음식이 겹침"), Seed));
			continue;
		}

		bool bHasTarget = false;
		for (int32 Position = 0; Position < Guaranteed.Num(); ++Position)
		{
			if (FoodTags[Guaranteed[Position]].Contains(EELB_CowCategory::Korea))
			{
				bHasTarget = true;
				++TargetPositionCounts[Position];
			}
		}
		if (!bHasTarget)
		{
			AddError(FString::Printf(TEXT("씨앗 %d: 보장 끼니에 한국 음식이 없음"), Seed));
		}
	}

	// 보장 음식이 한 자리에만 몰리면 자리로 목표 음식을 알 수 있으므로, 자리마다 골고루 나오는지 본다.
	for (int32 Position = 0; Position < TargetPositionCounts.Num(); ++Position)
	{
		TestTrue(FString::Printf(TEXT("%d번 자리에도 목표 음식이 나옴"), Position + 1), TargetPositionCounts[Position] > 30);
	}

	FRandomStream Random(3);
	TestEqual(TEXT("음식이 자리보다 적으면 있는 만큼만"), ELB_MealPicker::PickFoods({ { EELB_CowCategory::Korea }, { EELB_CowCategory::Japan } }, 4,
		EELB_CowCategory::Korea, Random).Num(), 2);
	TestEqual(TEXT("목표 계열 음식이 없어도 자리를 채움"), ELB_MealPicker::PickFoods(FoodTags, 4, EELB_CowCategory::Count, Random).Num(), 4);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
