// 1차 결과 소 8종의 데이터(DT_Cows)와 표시용 소(BP_ELB_DisplayCow) 외형 구성을 검증한다.

#include "../ELB_DisplayCow.h"
#include "../ELB_GameTypes.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowAppearanceDataTest, "EatLyingBeingCow.CowAppearance.AllPrimaryCows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 1차 소 8종 행이 모두 있고, 각 소의 머티리얼·품종 파츠가 모두 로드되며 외형 조합이 서로 구분되는지 확인한다.
bool FELB_CowAppearanceDataTest::RunTest(const FString& Parameters)
{
	UDataTable* CowTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Cows.DT_Cows"));
	if (!TestNotNull(TEXT("DT_Cows 로드"), CowTable))
	{
		return false;
	}

	UClass* DisplayCowBPClass = LoadClass<AELB_DisplayCow>(nullptr, TEXT("/Game/Blueprints/BP_ELB_DisplayCow.BP_ELB_DisplayCow_C"));
	if (!TestNotNull(TEXT("BP_ELB_DisplayCow 클래스 로드"), DisplayCowBPClass))
	{
		return false;
	}

	TMap<EELB_CowCategory, const FELB_CowRow*> RowsByCategory;
	for (const TPair<FName, uint8*>& Pair : CowTable->GetRowMap())
	{
		const FELB_CowRow* Row = reinterpret_cast<const FELB_CowRow*>(Pair.Value);
		if (Row != nullptr)
		{
			RowsByCategory.Add(Row->Category, Row);
		}
	}

	TSet<FString> Signatures;
	for (const EELB_CowCategory Category : TEnumRange<EELB_CowCategory>())
	{
		const FELB_CowRow* const* Found = RowsByCategory.Find(Category);
		const FString CatName = StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
		if (!TestNotNull(*FString::Printf(TEXT("%s 행 존재"), *CatName), Found))
		{
			continue;
		}

		const FELB_CowRow& Row = **Found;
		UMaterialInterface* Coat = Row.CoatMaterial.LoadSynchronous();
		TestNotNull(*FString::Printf(TEXT("%s CoatMaterial 로드"), *CatName), Coat);
		TestTrue(*FString::Printf(TEXT("%s 품종 파츠 1개 이상"), *CatName), Row.PartMeshes.Num() >= 1);

		TArray<FString> PartPaths;
		for (const TSoftObjectPtr<UStaticMesh>& PartPtr : Row.PartMeshes)
		{
			UStaticMesh* Mesh = PartPtr.LoadSynchronous();
			TestNotNull(*FString::Printf(TEXT("%s 파츠 메시 로드"), *CatName), Mesh);
			if (Mesh != nullptr)
			{
				PartPaths.Add(Mesh->GetPathName());
			}
		}

		const FString Sig = FString::Printf(TEXT("%s|%s|%.2f"),
			Coat != nullptr ? *Coat->GetPathName() : TEXT("None"),
			*FString::Join(PartPaths, TEXT("+")),
			Row.BodyScale);
		TestFalse(*FString::Printf(TEXT("%s 외형 조합 고유성"), *CatName), Signatures.Contains(Sig));
		Signatures.Add(Sig);
	}

	if (const FELB_CowRow* const* ItalyRow = RowsByCategory.Find(EELB_CowCategory::Italy))
	{
		TestTrue(TEXT("키아니나(Italy) 거대한 몸 배율 > 1.15"), (*ItalyRow)->BodyScale > 1.15f);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_CowAppearanceHybridGoldenTest, "EatLyingBeingCow.CowAppearance.HybridAndGolden",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 표시용 소(BP_ELB_DisplayCow)에 잡종소·황금소 머티리얼이 모두 연결되어 있고 반반·황금 외형 구성이 동작하는지 확인한다.
bool FELB_CowAppearanceHybridGoldenTest::RunTest(const FString& Parameters)
{
	UClass* DisplayCowBPClass = LoadClass<AELB_DisplayCow>(nullptr, TEXT("/Game/Blueprints/BP_ELB_DisplayCow.BP_ELB_DisplayCow_C"));
	if (!TestNotNull(TEXT("BP_ELB_DisplayCow 로드"), DisplayCowBPClass))
	{
		return false;
	}

	AELB_DisplayCow* TempCow = NewObject<AELB_DisplayCow>(GetTransientPackage(), DisplayCowBPClass);
	if (!TestNotNull(TEXT("임시 표시용 소 생성"), TempCow))
	{
		return false;
	}

	TestTrue(TEXT("잡종소(Dairy × UK) 외형 적용"), TempCow->SetHybridCategories(EELB_CowCategory::Dairy, EELB_CowCategory::UK));
	TestTrue(TEXT("잡종소 상태 플래그"), TempCow->IsHybridAppearance());
	TestFalse(TEXT("잡종소일 때 황금소 아님"), TempCow->IsGoldenAppearance());
	TestTrue(TEXT("잡종소 양쪽 파츠 결합(3 + 4 = 7개)"), TempCow->GetActivePartCount() == 7);
	TestNotNull(TEXT("잡종소 몸통 머티리얼 적용"), TempCow->GetAppliedCoatMaterial());

	TestTrue(TEXT("황금소(Highland) 외형 적용"), TempCow->SetGoldenCategory(EELB_CowCategory::UK));
	TestTrue(TEXT("황금소 상태 플래그"), TempCow->IsGoldenAppearance());
	TestFalse(TEXT("황금소일 때 잡종소 아님"), TempCow->IsHybridAppearance());
	TestTrue(TEXT("황금소 파츠 수 유지(Highland 4개)"), TempCow->GetActivePartCount() == 4);

	UMaterialInterface* GoldenMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_ELB_GoldenCow.M_ELB_GoldenCow"));
	TestNotNull(TEXT("M_ELB_GoldenCow 로드"), GoldenMat);
	TestTrue(TEXT("황금소 몸통에 M_ELB_GoldenCow 적용"), TempCow->GetAppliedCoatMaterial() == GoldenMat);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
