// 도감 초상/실루엣 텍스처 17종 로드와 황금소 결과 문구의 중첩 괄호 없음을 검증한다.

#include "../ELB_GameTypes.h"
#include "../ELB_RunSummary.h"
#include "../ELB_SaveGame.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// 문자열 안에 여는 괄호가 닫히기 전에 다시 여는 중첩 괄호("(( ... ))" 또는 "( ... ( ... ) )")가 있는지 확인한다.
	bool HasNestedParentheses(const FString& Text)
	{
		int32 Depth = 0;
		for (const TCHAR Ch : Text)
		{
			if (Ch == TEXT('('))
			{
				++Depth;
				if (Depth >= 2)
				{
					return true;
				}
			}
			else if (Ch == TEXT(')'))
			{
				Depth = FMath::Max(0, Depth - 1);
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_UIPolishIconsAndTextTest, "EatLyingBeingCow.UIPolish.IconsAndGoldenText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_UIPolishIconsAndTextTest::RunTest(const FString& Parameters)
{
	// 1) 도감 17개 항목의 초상/실루엣 텍스처가 모두 로드되고 256x256 크기인지 확인
	TArray<FName> DexKeys;
	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		DexKeys.Add(ELB_CowDex::GetCowKey(Category));
	}
	DexKeys.Append({ TEXT("Hybrid"), TEXT("Golden"), TEXT("HalfCow"), TEXT("Human") });

	for (const FName Key : DexKeys)
	{
		const FString AssetName = FString::Printf(TEXT("T_ELB_Dex_%s"), *Key.ToString());
		const FString AssetPath = FString::Printf(TEXT("/Game/UI/%s.%s"), *AssetName, *AssetName);
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *AssetPath);
		if (!TestNotNull(*FString::Printf(TEXT("%s 로드"), *AssetName), Tex))
		{
			return false;
		}
		TestEqual(*FString::Printf(TEXT("%s 원본 크기 256x256"), *AssetName), Tex->GetImportedSize(), FIntPoint(256, 256));
	}

	// 2) 모든 계열의 황금소·잡종소·일반 소 결과 이름에 중첩 괄호가 없는지 확인
	const UDataTable* CowTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Cows.DT_Cows"));
	if (!TestNotNull(TEXT("DT_Cows 로드"), CowTable))
	{
		return false;
	}
	const TArray<FELB_CowRow> CowRows = ELB_RunSummary::GetSortedCowRows(CowTable);

	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		FELB_JudgeResult GoldenResult;
		GoldenResult.Outcome = EELB_JudgeOutcome::Golden;
		GoldenResult.TopCategory = Category;
		GoldenResult.CowPower = 300.0f;
		GoldenResult.PurityPercent = 85.0f;

		const FString GoldenText = ELB_RunSummary::GetResultDisplayText(CowRows, GoldenResult).ToString();
		TestFalse(*FString::Printf(TEXT("황금소 결과 문구 비어 있지 않음 (%s)"), *GoldenText), GoldenText.IsEmpty());
		TestFalse(*FString::Printf(TEXT("황금소 결과 문구에 중첩 괄호 없음 (%s)"), *GoldenText), HasNestedParentheses(GoldenText));

		// 잡종소 이름은 소마다 한 줄씩 두 줄이다.
		FELB_JudgeResult HybridResult = GoldenResult;
		HybridResult.Outcome = EELB_JudgeOutcome::Hybrid;
		HybridResult.SecondCategory = Category == EELB_CowCategory::Korea ? EELB_CowCategory::Dairy : EELB_CowCategory::Korea;
		TArray<FString> HybridLines;
		ELB_RunSummary::GetResultDisplayText(CowRows, HybridResult).ToString().ParseIntoArrayLines(HybridLines);
		if (TestEqual(TEXT("잡종소 이름 줄 수"), HybridLines.Num(), 2))
		{
			TestEqual(TEXT("잡종소 첫 줄은 1위 소 이름"), HybridLines[0], ELB_RunSummary::GetCowDisplayText(CowRows, Category).ToString());
			TestTrue(TEXT("잡종소 둘째 줄에 2위 소 이름"),
				HybridLines[1].Contains(ELB_RunSummary::GetCowDisplayText(CowRows, HybridResult.SecondCategory).ToString()));
			TestFalse(TEXT("잡종소 이름에 역슬래시 없음"), HybridLines[0].Contains(TEXT("\\")) || HybridLines[1].Contains(TEXT("\\")));
		}
		TestEqual(TEXT("잡종소만 두 줄 이름"), ELB_RunSummary::MakeResultSummary(CowRows, HybridResult, EELB_Gender::Female, EELB_DexRecordChange::None, 0.0f).bTwoLineName, true);
		TestEqual(TEXT("황금소는 한 줄 이름"), ELB_RunSummary::MakeResultSummary(CowRows, GoldenResult, EELB_Gender::Female, EELB_DexRecordChange::None, 0.0f).bTwoLineName, false);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
