// 1차 음식 27종의 데이터(DT_Foods) 3D 메시 연결과 식탁(BP_Table)의 서빙·클릭 충돌·제거 동작을 검증한다.

#include "../ELB_DiningTable.h"
#include "../ELB_FoodLabelLayout.h"
#include "../ELB_GameTypes.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// 화면에서 이름표가 차지하는 사각형.
	FBox2D GetLabelArea(const ELB_FoodLabelLayout::FPlacement& Placement, const FVector2D& LabelSize)
	{
		const FVector2D TopLeft = Placement.Anchor - Placement.Pivot * LabelSize;
		return FBox2D(TopLeft, TopLeft + LabelSize);
	}

	// 테두리만 맞닿은 것은 겹침으로 보지 않는다.
	bool AreasOverlap(const FBox2D& A, const FBox2D& B)
	{
		return A.Min.X < B.Max.X - 0.01 && B.Min.X < A.Max.X - 0.01 && A.Min.Y < B.Max.Y - 0.01 && B.Min.Y < A.Max.Y - 0.01;
	}
}

// 이름표가 음식이나 다른 이름표와 겹치지 않는지, 카메라를 돌린 것처럼 음식 배치를 한 바퀴 돌려 가며 확인한다.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_FoodLabelLayoutTest, "EatLyingBeingCow.FoodPresentation.LabelLayout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_FoodLabelLayoutTest::RunTest(const FString& Parameters)
{
	const FVector2D FoodExtent(20.0, 14.0);
	const FVector2D LabelSize(80.0, 18.0);
	for (int32 Degrees = 0; Degrees < 360; Degrees += 5)
	{
		TArray<FBox2D> Foods;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const double Angle = FMath::DegreesToRadians(Degrees + Index * 90.0);
			const FVector2D Center(640.0 + FMath::Cos(Angle) * 62.0, 360.0 + FMath::Sin(Angle) * 44.0);
			Foods.Add(FBox2D(Center - FoodExtent, Center + FoodExtent));
		}

		const TArray<ELB_FoodLabelLayout::FPlacement> Placements = ELB_FoodLabelLayout::Place(Foods);
		if (!TestEqual(TEXT("이름표 자리 개수"), Placements.Num(), 4))
		{
			return false;
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FBox2D Label = GetLabelArea(Placements[Index], LabelSize);
			for (int32 Other = 0; Other < 4; ++Other)
			{
				TestFalse(*FString::Printf(TEXT("%d도: 이름표 %d이 음식 %d을 가리지 않음"), Degrees, Index + 1, Other + 1), AreasOverlap(Label, Foods[Other]));
				if (Other > Index)
				{
					TestFalse(*FString::Printf(TEXT("%d도: 이름표 %d과 %d이 겹치지 않음"), Degrees, Index + 1, Other + 1),
						AreasOverlap(Label, GetLabelArea(Placements[Other], LabelSize)));
				}
			}
		}
	}

	const TArray<ELB_FoodLabelLayout::FPlacement> Single = ELB_FoodLabelLayout::Place({ FBox2D(FVector2D(0.0, 0.0), FVector2D(40.0, 20.0)) });
	TestTrue(TEXT("음식이 하나면 이름표는 위쪽"), Single.Num() == 1 && Single[0].Pivot.Equals(FVector2D(0.5, 1.0)) && Single[0].Anchor.Equals(FVector2D(20.0, 0.0)));
	TestEqual(TEXT("음식이 없으면 자리 없음"), ELB_FoodLabelLayout::Place({}).Num(), 0);
	return true;
}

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
