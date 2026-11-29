// 1차 음식 27종의 데이터(DT_Foods) 3D 메시 연결과 식탁(BP_Table)의 서빙·클릭 충돌·제거 동작을 검증한다.

#include "../ELB_DiningTable.h"
#include "../ELB_GameTypes.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_FoodPresentationTest, "EatLyingBeingCow.FoodPresentation.AllPrimaryFoods",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_FoodPresentationTest::RunTest(const FString& Parameters)
{
	UDataTable* FoodTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Foods.DT_Foods"));
	if (!TestNotNull(TEXT("DT_Foods 로드"), FoodTable))
	{
		return false;
	}

	TestTrue(TEXT("DT_Foods 행 구조가 FELB_FoodRow"), FoodTable->GetRowStruct() == FELB_FoodRow::StaticStruct());
	const TArray<FName> RowNames = FoodTable->GetRowNames();
	if (!TestEqual(TEXT("1차 음식 27종 행 개수"), RowNames.Num(), 27))
	{
		return false;
	}

	TSet<FString> MeshPaths;
	TArray<const FELB_FoodRow*> SampleRows;
	for (const FName RowName : RowNames)
	{
		const FELB_FoodRow* Row = FoodTable->FindRow<FELB_FoodRow>(RowName, TEXT("FoodPresentationTest"), false);
		if (!TestNotNull(*FString::Printf(TEXT("%s 행 존재"), *RowName.ToString()), Row))
		{
			continue;
		}

		TestFalse(*FString::Printf(TEXT("%s 이름 비어 있지 않음"), *RowName.ToString()), Row->DisplayName.IsEmpty());
		UStaticMesh* Mesh = Row->FoodMesh.LoadSynchronous();
		TestNotNull(*FString::Printf(TEXT("%s FoodMesh 로드"), *RowName.ToString()), Mesh);
		if (Mesh != nullptr)
		{
			TestTrue(*FString::Printf(TEXT("%s 3D 메시 삼각형 존재"), *RowName.ToString()), Mesh->GetNumTriangles(0) > 40);
			if (Mesh->GetBodySetup() != nullptr)
			{
				TestTrue(*FString::Printf(TEXT("%s 클릭용 단순 충돌 보유"), *RowName.ToString()),
					Mesh->GetBodySetup()->AggGeom.GetElementCount() > 0);
			}
			TestFalse(*FString::Printf(TEXT("%s 고유 3D 메시 경로"), *RowName.ToString()), MeshPaths.Contains(Mesh->GetPathName()));
			MeshPaths.Add(Mesh->GetPathName());
		}

		if (SampleRows.Num() < 4)
		{
			SampleRows.Add(Row);
		}
	}

	TestEqual(TEXT("27종 모두 서로 다른 3D 음식 메시 보유"), MeshPaths.Num(), 27);

	UClass* TableBPClass = LoadClass<AELB_DiningTable>(nullptr, TEXT("/Game/Blueprints/BP_Table.BP_Table_C"));
	if (!TestNotNull(TEXT("BP_Table 클래스 로드"), TableBPClass))
	{
		return false;
	}

	AELB_DiningTable* TempTable = NewObject<AELB_DiningTable>(GetTransientPackage(), TableBPClass);
	if (!TestNotNull(TEXT("임시 식탁 생성"), TempTable))
	{
		return false;
	}

	TestNotNull(TEXT("BP_Table DefaultPlateMesh 지정됨"), TempTable->GetDefaultPlateMesh());

	TempTable->ServeFoods(SampleRows);
	TestEqual(TEXT("음식 4개 서빙 후 남은 자리 수"), TempTable->GetServedFoodSlotIndices().Num(), 4);
	for (int32 SlotIdx = 0; SlotIdx < 4; ++SlotIdx)
	{
		TestTrue(*FString::Printf(TEXT("자리 %d 서빙 상태"), SlotIdx + 1), TempTable->IsFoodServed(SlotIdx));
		TestTrue(*FString::Printf(TEXT("자리 %d에 해당 3D 음식 메시 적용"), SlotIdx + 1),
			TempTable->GetServedFoodMesh(SlotIdx) == SampleRows[SlotIdx]->FoodMesh.Get());
		const FString LabelStr = TempTable->GetServedFoodLabel(SlotIdx).ToString();
		TestTrue(*FString::Printf(TEXT("자리 %d 번호 표시 포함"), SlotIdx + 1),
			LabelStr.StartsWith(FString::Printf(TEXT("%d:"), SlotIdx + 1)));
	}

	TempTable->RemoveFood(1);
	TestFalse(TEXT("먹은 자리(2번) 비워짐"), TempTable->IsFoodServed(1));
	TestEqual(TEXT("1개 먹은 뒤 남은 자리 수 3개"), TempTable->GetServedFoodSlotIndices().Num(), 3);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
