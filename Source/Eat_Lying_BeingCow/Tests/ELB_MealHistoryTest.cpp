// 먹은 기록과, 음식 정보 화면에 쓰는 국기·음식 그림·힌트 문구가 빠짐없이 있는지 확인한다.

#include "../ELB_GameTypes.h"
#include "../ELB_MealHistory.h"
#include "../ELB_SaveGame.h"
#include "../UI/ELB_FoodInfoWidget.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_MealHistoryTest, "EatLyingBeingCow.MealHistory.Record",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_MealHistoryTest::RunTest(const FString& Parameters)
{
	FELB_MealHistory History;
	History.Reset(9);
	TestEqual(TEXT("9끼 자리"), History.GetMeals().Num(), 9);

	const int32 Before = History.GetVersion();
	History.AddFood(0, TEXT("Sushi"));
	History.AddFood(0, TEXT("Milk"));
	History.FinishMeal(0);
	History.FinishMeal(1);
	History.AddFood(20, TEXT("Milk"));
	TestEqual(TEXT("먹은 순서대로"), History.GetMeals()[0].FoodRowNames, TArray<FName>({ TEXT("Sushi"), TEXT("Milk") }));
	TestTrue(TEXT("안 먹고 잔 끼니는 끝났는데 음식이 없음"), History.GetMeals()[1].bFinished && History.GetMeals()[1].FoodRowNames.IsEmpty());
	TestFalse(TEXT("아직 안 온 끼니"), History.GetMeals()[2].bFinished);
	TestEqual(TEXT("바뀐 만큼 버전이 커짐"), History.GetVersion(), Before + 4);

	History.Reset(9);
	TestTrue(TEXT("새 판은 비어 있음"), History.GetMeals()[0].FoodRowNames.IsEmpty() && !History.GetMeals()[0].bFinished);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_FoodVisualsTest, "EatLyingBeingCow.FoodInfo.Visuals",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_FoodVisualsTest::RunTest(const FString& Parameters)
{
	TArray<FName> DexKeys = { TEXT("Hybrid"), TEXT("Golden"), TEXT("HalfCow"), TEXT("Human") };
	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		const FString Name = StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
		TestNotNull(*FString::Printf(TEXT("%s 국기·기호 그림"), *Name), ELB_FoodVisuals::LoadFlag(Category));
		TestFalse(*FString::Printf(TEXT("%s 나라 이름"), *Name), ELB_FoodVisuals::GetCountryName(Category).IsEmpty());
		DexKeys.Add(ELB_CowDex::GetCowKey(Category));
	}

	// 문구 표에 없는 키는 <MISSING STRING TABLE ENTRY>로 나온다.
	for (const FName Key : DexKeys)
	{
		const FString Hint = FText::FromStringTable(TEXT("ST_UI"), FString::Printf(TEXT("Hint_%s"), *Key.ToString())).ToString();
		TestFalse(*FString::Printf(TEXT("%s 힌트 문구 있음"), *Key.ToString()), Hint.IsEmpty() || Hint.Contains(TEXT("MISSING")));
	}

	const UDataTable* FoodTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Foods.DT_Foods"));
	if (!TestNotNull(TEXT("DT_Foods 로드"), FoodTable))
	{
		return false;
	}
	for (const FName RowName : FoodTable->GetRowNames())
	{
		TestNotNull(*FString::Printf(TEXT("%s 음식 그림"), *RowName.ToString()), ELB_FoodVisuals::LoadFood(RowName));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
