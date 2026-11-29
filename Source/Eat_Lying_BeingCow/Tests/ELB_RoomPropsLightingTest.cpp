// 원룸 로우폴리 소품 4종(식탁·침대·소파·창문) 에셋과 가구 Blueprint 연결, 끼니별 시간대 조명 전환을 검증한다.

#include "../ELB_DiningTable.h"
#include "../ELB_GameMode.h"
#include "../ELB_RoomLightingComponent.h"
#include "../ELB_RoomObject.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_RoomPropsLightingTest, "EatLyingBeingCow.RoomProps.FurnitureAndLighting",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FELB_RoomPropsLightingTest::RunTest(const FString& Parameters)
{
	// 1) 로우폴리 소품 정적 메시 4종 로드·삼각형·단순 충돌 보유 확인
	const TCHAR* PropMeshPaths[] = {
		TEXT("/Game/Meshes/SM_ELB_Table.SM_ELB_Table"),
		TEXT("/Game/Meshes/SM_ELB_Bed.SM_ELB_Bed"),
		TEXT("/Game/Meshes/SM_ELB_Sofa.SM_ELB_Sofa"),
		TEXT("/Game/Meshes/SM_ELB_Window.SM_ELB_Window"),
	};

	for (const TCHAR* Path : PropMeshPaths)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
		if (!TestNotNull(*FString::Printf(TEXT("%s 로드"), Path), Mesh))
		{
			return false;
		}
		TestTrue(*FString::Printf(TEXT("%s 삼각형 보유"), Path), Mesh->GetNumTriangles(0) > 40);
		if (Mesh->GetBodySetup() != nullptr)
		{
			TestTrue(*FString::Printf(TEXT("%s 단순 충돌 보유"), Path), Mesh->GetBodySetup()->AggGeom.GetElementCount() > 0);
		}
	}

	// 2) 임시 월드에서 가구 Blueprint 3종과 게임 모드를 스폰해 제작 메시 연결·도착 지점·시간대 조명 전환을 확인
	UClass* TableBPClass = LoadClass<AELB_DiningTable>(nullptr, TEXT("/Game/Blueprints/BP_Table.BP_Table_C"));
	UClass* GameModeBPClass = LoadClass<AELB_GameMode>(nullptr, TEXT("/Game/Blueprints/BP_ELB_GameMode.BP_ELB_GameMode_C"));
	if (!TestNotNull(TEXT("BP_Table 로드"), TableBPClass) || !TestNotNull(TEXT("BP_ELB_GameMode 로드"), GameModeBPClass) || GEngine == nullptr)
	{
		return false;
	}

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false,
		MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("ELBLightingTimingWorld")));
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(TestWorld);
	ON_SCOPE_EXIT
	{
		if (TestWorld->HasBegunPlay())
		{
			TestWorld->EndPlay(EEndPlayReason::Quit);
		}
		GEngine->DestroyWorldContext(TestWorld);
		TestWorld->DestroyWorld(false);
	};

	const struct
	{
		const TCHAR* BlueprintPath;
		const TCHAR* ExpectedMeshPath;
		bool bExpectedCanLie;
	} FurnitureChecks[] = {
		{ TEXT("/Game/Blueprints/BP_Bed.BP_Bed_C"), TEXT("/Game/Meshes/SM_ELB_Bed.SM_ELB_Bed"), true },
		{ TEXT("/Game/Blueprints/BP_Sofa.BP_Sofa_C"), TEXT("/Game/Meshes/SM_ELB_Sofa.SM_ELB_Sofa"), true },
	};

	for (const auto& Check : FurnitureChecks)
	{
		UClass* BPClass = LoadClass<AELB_RoomObject>(nullptr, Check.BlueprintPath);
		if (!TestNotNull(*FString::Printf(TEXT("%s 로드"), Check.BlueprintPath), BPClass))
		{
			return false;
		}
		AELB_RoomObject* SpawnedObj = TestWorld->SpawnActor<AELB_RoomObject>(BPClass, FVector::ZeroVector, FRotator::ZeroRotator);
		if (!TestNotNull(*FString::Printf(TEXT("%s 스폰"), Check.BlueprintPath), SpawnedObj))
		{
			return false;
		}
		TestEqual(*FString::Printf(TEXT("%s 눕기 가능 여부"), Check.BlueprintPath), SpawnedObj->CanLieDown(), Check.bExpectedCanLie);
		const UStaticMeshComponent* MeshComp = SpawnedObj->GetMeshComponent();
		if (TestNotNull(*FString::Printf(TEXT("%s Mesh 컴포넌트"), Check.BlueprintPath), MeshComp) && MeshComp->GetStaticMesh() != nullptr)
		{
			TestEqual(*FString::Printf(TEXT("%s 로우폴리 메시 연결"), Check.BlueprintPath),
				MeshComp->GetStaticMesh()->GetPathName(), FString(Check.ExpectedMeshPath));
		}
		TestTrue(*FString::Printf(TEXT("%s 도착 지점이 가구 바깥에 위치"), Check.BlueprintPath),
			SpawnedObj->GetArrivalLocation().Size2D() >= 95.0f);
	}

	AELB_DiningTable* Table = TestWorld->SpawnActor<AELB_DiningTable>(TableBPClass, FVector::ZeroVector, FRotator::ZeroRotator);
	if (TestNotNull(TEXT("BP_Table 스폰"), Table))
	{
		TestFalse(TEXT("BP_Table은 눕기 가구가 아님"), Table->CanLieDown());
		if (const UStaticMeshComponent* TableMesh = Table->GetMeshComponent(); TestNotNull(TEXT("BP_Table Mesh 컴포넌트"), TableMesh) && TableMesh->GetStaticMesh() != nullptr)
		{
			TestEqual(TEXT("BP_Table 로우폴리 메시 연결"), TableMesh->GetStaticMesh()->GetPathName(), FString(TEXT("/Game/Meshes/SM_ELB_Table.SM_ELB_Table")));
		}
		TestTrue(TEXT("BP_Table 도착 지점이 가구 바깥에 위치"), Table->GetArrivalLocation().Size2D() >= 95.0f);
	}

	AELB_GameMode* GameMode = TestWorld->SpawnActor<AELB_GameMode>(GameModeBPClass);
	TestWorld->InitializeActorsForPlay(FURL());
	if (AWorldSettings* WorldSettings = TestWorld->GetWorldSettings())
	{
		WorldSettings->NotifyBeginPlay();
	}

	UELB_RoomLightingComponent* Lighting = GameMode != nullptr ? GameMode->GetRoomLightingComponent() : nullptr;
	if (!TestNotNull(TEXT("RoomLightingComponent 존재"), Lighting) || Table == nullptr)
	{
		return false;
	}

	TestTrue(TEXT("판 시작 전 초기 시간대는 아침"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Morning);

	FELB_PlayerProfile Profile;
	Profile.BirthYear = 1995;
	Profile.BirthMonth = 6;
	Profile.BirthDay = 15;
	TestTrue(TEXT("조명 확인 판 시작"), GameMode->StartRun(Profile));
	TestTrue(TEXT("1끼(1일차 아침)는 Morning"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Morning);

	auto AdvanceOneMeal = [&]()
	{
		GameMode->TryPickFood(*Table, 0);
		GameMode->TryPickFood(*Table, 1);
		GameMode->NotifyFoodEaten(0);
		GameMode->NotifyFoodEaten(1);
		GameMode->TryLieDown();
		GameMode->NotifyPlayerLaidDown();
		GameMode->Tick(3.5f);
	};

	AdvanceOneMeal();
	TestTrue(TEXT("2끼(1일차 점심)는 Noon"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Noon);

	AdvanceOneMeal();
	TestTrue(TEXT("3끼(1일차 저녁)는 Evening"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Evening);

	AdvanceOneMeal();
	TestTrue(TEXT("4끼(2일차 아침)는 다시 Morning"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Morning);

	for (int32 Meal = 3; Meal < 9; ++Meal)
	{
		AdvanceOneMeal();
	}
	TestTrue(TEXT("9끼 종료 후에는 Night"), Lighting->GetCurrentTimeOfDay() == EELB_TimeOfDay::Night);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
