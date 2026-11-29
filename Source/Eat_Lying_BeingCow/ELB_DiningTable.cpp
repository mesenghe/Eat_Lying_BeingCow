#include "ELB_DiningTable.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "ELB_FoodLabelLayout.h"
#include "Engine/CollisionProfile.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "UI/ELB_FoodLabelWidget.h"
#include "UI/ELB_HUD.h"

namespace
{
	// 원룸 고정 카메라(-750, -750, 800)를 정면으로 향하도록 음식 자리 기본 방향을 맞춘다.
	const FRotator DefaultSlotRotation(0.0f, -135.0f, 0.0f);

	// 카메라 위치를 알 수 없을 때 이름표를 두는 음식 위 높이.
	const FVector DefaultLabelOffset(0.0f, 0.0f, 22.0f);

	// 음식 메시가 화면에서 차지하는 사각형을 구한다. 화면 밖이라 구할 수 없으면 false를 돌려준다.
	bool ProjectFoodArea(const APlayerController& PlayerController, const UStaticMeshComponent& FoodSlot, FBox2D& OutArea)
	{
		FVector LocalMin;
		FVector LocalMax;
		FoodSlot.GetLocalBounds(LocalMin, LocalMax);

		OutArea = FBox2D(ForceInit);
		for (int32 Corner = 0; Corner < 8; ++Corner)
		{
			const FVector LocalCorner((Corner & 1) ? LocalMax.X : LocalMin.X, (Corner & 2) ? LocalMax.Y : LocalMin.Y, (Corner & 4) ? LocalMax.Z : LocalMin.Z);
			FVector2D ScreenPosition;
			if (!PlayerController.ProjectWorldLocationToScreen(FoodSlot.GetComponentTransform().TransformPosition(LocalCorner), ScreenPosition))
			{
				return false;
			}
			OutArea += ScreenPosition;
		}
		return true;
	}
}

AELB_DiningTable::AELB_DiningTable()
{
	FoodSlot1 = CreateFoodSlot(TEXT("FoodSlot1"));
	FoodSlot2 = CreateFoodSlot(TEXT("FoodSlot2"));
	FoodSlot3 = CreateFoodSlot(TEXT("FoodSlot3"));
	FoodSlot4 = CreateFoodSlot(TEXT("FoodSlot4"));

	FoodLabel1 = CreateFoodLabel(TEXT("FoodLabel1"), FoodSlot1);
	FoodLabel2 = CreateFoodLabel(TEXT("FoodLabel2"), FoodSlot2);
	FoodLabel3 = CreateFoodLabel(TEXT("FoodLabel3"), FoodSlot3);
	FoodLabel4 = CreateFoodLabel(TEXT("FoodLabel4"), FoodSlot4);

	AppliedMeshes.SetNum(4);
	AppliedLabels.SetNum(4);
}

UStaticMeshComponent* AELB_DiningTable::CreateFoodSlot(FName SlotName)
{
	UStaticMeshComponent* FoodSlot = CreateDefaultSubobject<UStaticMeshComponent>(SlotName);
	FoodSlot->SetupAttachment(GetRootComponent());
	FoodSlot->SetMobility(EComponentMobility::Movable);
	FoodSlot->SetRelativeRotation(DefaultSlotRotation);
	FoodSlot->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	FoodSlot->SetCanEverAffectNavigation(false);
	FoodSlot->SetCastShadow(true);
	return FoodSlot;
}

UWidgetComponent* AELB_DiningTable::CreateFoodLabel(FName LabelName, UStaticMeshComponent* ParentSlot)
{
	UWidgetComponent* FoodLabel = CreateDefaultSubobject<UWidgetComponent>(LabelName);
	FoodLabel->SetupAttachment(ParentSlot);
	FoodLabel->SetMobility(EComponentMobility::Movable);
	FoodLabel->SetRelativeLocation(DefaultLabelOffset);
	FoodLabel->SetWidgetSpace(EWidgetSpace::Screen);
	FoodLabel->SetDrawAtDesiredSize(true);
	FoodLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FoodLabel->SetCanEverAffectNavigation(false);
	FoodLabel->SetVisibility(false);
	return FoodLabel;
}

void AELB_DiningTable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyAppearanceDefaults();
}

void AELB_DiningTable::BeginPlay()
{
	Super::BeginPlay();
	ApplyAppearanceDefaults();
	ClearAllFoods();

#if !UE_BUILD_SHIPPING
	PreviewFoodsCommand = IConsoleManager::Get().RegisterConsoleCommand(
		TEXT("ELB.PreviewFoods"),
		TEXT("확인용 음식 3D 미리보기. ELB.PreviewFoods 쪽번호 (9개씩 3D 전시장 표시) / ELB.PreviewFoods Table [시작번호] (식탁에 4개 배치) / ELB.PreviewFoods Off"),
		FConsoleCommandWithArgsDelegate::CreateUObject(this, &AELB_DiningTable::HandlePreviewFoodsCommand));
#endif
}

void AELB_DiningTable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
#if !UE_BUILD_SHIPPING
	if (PreviewFoodsCommand != nullptr)
	{
		IConsoleManager::Get().UnregisterConsoleObject(PreviewFoodsCommand);
		PreviewFoodsCommand = nullptr;
	}
	ClearPreviewStage();
#endif
	Super::EndPlay(EndPlayReason);
}

TArray<UStaticMeshComponent*, TInlineAllocator<4>> AELB_DiningTable::GetFoodSlots() const
{
	return { FoodSlot1, FoodSlot2, FoodSlot3, FoodSlot4 };
}

TArray<UWidgetComponent*, TInlineAllocator<4>> AELB_DiningTable::GetFoodLabels() const
{
	return { FoodLabel1, FoodLabel2, FoodLabel3, FoodLabel4 };
}

void AELB_DiningTable::ApplyAppearanceDefaults()
{
	if (DefaultPlateMesh == nullptr)
	{
		return;
	}

	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> Slots = GetFoodSlots();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Slots[Index] != nullptr && (!AppliedMeshes.IsValidIndex(Index) || AppliedMeshes[Index] == nullptr))
		{
			Slots[Index]->SetStaticMesh(DefaultPlateMesh);
		}
	}
}

void AELB_DiningTable::ServeFoods(const TArray<const FELB_FoodRow*>& Foods)
{
	const int32 SlotCount = GetFoodSlots().Num();
	if (AppliedMeshes.Num() < SlotCount)
	{
		AppliedMeshes.SetNum(SlotCount);
	}
	if (AppliedLabels.Num() < SlotCount)
	{
		AppliedLabels.SetNum(SlotCount);
	}

	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		const FELB_FoodRow* Food = Foods.IsValidIndex(SlotIndex) ? Foods[SlotIndex] : nullptr;
		if (Food != nullptr)
		{
			ApplySlotFoodVisual(SlotIndex, Food);
			SetFoodServed(SlotIndex, true);
		}
		else
		{
			SetFoodServed(SlotIndex, false);
		}
	}
	ArrangeFoodLabels();
}

void AELB_DiningTable::ArrangeFoodLabels()
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (PlayerController == nullptr || PlayerController->PlayerCameraManager == nullptr)
	{
		return;
	}

	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> Slots = GetFoodSlots();
	const TArray<UWidgetComponent*, TInlineAllocator<4>> Labels = GetFoodLabels();
	TArray<FBox2D> FoodAreas;
	TArray<int32> SlotIndices;
	for (const int32 SlotIndex : GetServedFoodSlotIndices())
	{
		FBox2D Area;
		if (Labels[SlotIndex] != nullptr && ProjectFoodArea(*PlayerController, *Slots[SlotIndex], Area))
		{
			FoodAreas.Add(Area);
			SlotIndices.Add(SlotIndex);
		}
	}

	// 이름표 컴포넌트는 월드 위치로 자리를 정하므로, 화면 자리를 음식과 같은 깊이의 월드 위치로 되돌린다.
	const FVector CameraForward = PlayerController->PlayerCameraManager->GetCameraRotation().Vector();
	const TArray<ELB_FoodLabelLayout::FPlacement> Placements = ELB_FoodLabelLayout::Place(FoodAreas);
	for (int32 Index = 0; Index < Placements.Num(); ++Index)
	{
		FVector RayOrigin;
		FVector RayDirection;
		if (PlayerController->DeprojectScreenPositionToWorld(Placements[Index].Anchor.X, Placements[Index].Anchor.Y, RayOrigin, RayDirection))
		{
			const FPlane FoodPlane(Slots[SlotIndices[Index]]->GetComponentLocation(), CameraForward);
			UWidgetComponent* Label = Labels[SlotIndices[Index]];
			Label->SetWorldLocation(FMath::RayPlaneIntersection(RayOrigin, RayDirection, FoodPlane));
			Label->SetPivot(Placements[Index].Pivot);
		}
	}
}

void AELB_DiningTable::ApplySlotFoodVisual(int32 SlotIndex, const FELB_FoodRow* Food)
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> Slots = GetFoodSlots();
	const TArray<UWidgetComponent*, TInlineAllocator<4>> Labels = GetFoodLabels();
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex] == nullptr || Food == nullptr)
	{
		return;
	}

	UStaticMesh* LoadedMesh = Food->FoodMesh.LoadSynchronous();
	AppliedMeshes[SlotIndex] = LoadedMesh;
	Slots[SlotIndex]->SetStaticMesh(LoadedMesh != nullptr ? LoadedMesh : DefaultPlateMesh.Get());

	const FText LabelText = FText::Format(
		FText::FromStringTable(TEXT("ST_UI"), TEXT("Hud_Food")),
		FText::AsNumber(SlotIndex + 1),
		Food->DisplayName);
	AppliedLabels[SlotIndex] = LabelText;

	UWidgetComponent* LabelComp = Labels[SlotIndex];
	if (LabelComp != nullptr && GetWorld() != nullptr && FSlateApplication::IsInitialized() && !IsRunningCommandlet())
	{
		UELB_FoodLabelWidget* LabelWidget = Cast<UELB_FoodLabelWidget>(LabelComp->GetWidget());
		if (LabelWidget == nullptr)
		{
			LabelWidget = UELB_FoodLabelWidget::Create(GetWorld(), LabelText);
			LabelComp->SetWidget(LabelWidget);
		}
		else
		{
			LabelWidget->SetLabelText(LabelText);
		}
	}
}

void AELB_DiningTable::ServeAllFoods()
{
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		SetFoodServed(SlotIndex, true);
	}
}

void AELB_DiningTable::ClearAllFoods()
{
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		SetFoodServed(SlotIndex, false);
	}
}

int32 AELB_DiningTable::FindFoodSlotIndex(const UPrimitiveComponent* Component) const
{
	if (Component == nullptr)
	{
		return INDEX_NONE;
	}

	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> Slots = GetFoodSlots();
	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		if (Component == Slots[SlotIndex] || Component->GetAttachParent() == Slots[SlotIndex])
		{
			return SlotIndex;
		}
	}
	return INDEX_NONE;
}

bool AELB_DiningTable::IsFoodServed(int32 SlotIndex) const
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> FoodSlots = GetFoodSlots();
	return FoodSlots.IsValidIndex(SlotIndex) && FoodSlots[SlotIndex] != nullptr && FoodSlots[SlotIndex]->IsVisible();
}

void AELB_DiningTable::RemoveFood(int32 SlotIndex)
{
	SetFoodServed(SlotIndex, false);
}

TArray<int32> AELB_DiningTable::GetServedFoodSlotIndices() const
{
	TArray<int32> ServedIndices;
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		if (IsFoodServed(SlotIndex))
		{
			ServedIndices.Add(SlotIndex);
		}
	}
	return ServedIndices;
}

int32 AELB_DiningTable::GetFoodSlotCount() const
{
	return GetFoodSlots().Num();
}

const UStaticMesh* AELB_DiningTable::GetServedFoodMesh(int32 SlotIndex) const
{
	return AppliedMeshes.IsValidIndex(SlotIndex) ? AppliedMeshes[SlotIndex].Get() : nullptr;
}

FText AELB_DiningTable::GetServedFoodLabel(int32 SlotIndex) const
{
	return AppliedLabels.IsValidIndex(SlotIndex) ? AppliedLabels[SlotIndex] : FText::GetEmpty();
}

void AELB_DiningTable::SetFoodServed(int32 SlotIndex, bool bServed)
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> Slots = GetFoodSlots();
	const TArray<UWidgetComponent*, TInlineAllocator<4>> Labels = GetFoodLabels();
	if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex] == nullptr)
	{
		return;
	}

	Slots[SlotIndex]->SetVisibility(bServed);
	Slots[SlotIndex]->SetCollisionEnabled(bServed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);

	if (Labels[SlotIndex] != nullptr)
	{
		const bool bShowLabel = bServed && Labels[SlotIndex]->GetWidget() != nullptr;
		Labels[SlotIndex]->SetVisibility(bShowLabel);
	}
}

#if !UE_BUILD_SHIPPING
void AELB_DiningTable::ClearPreviewStage()
{
	if (PreviewStageActor.IsValid())
	{
		PreviewStageActor->Destroy();
		PreviewStageActor.Reset();
	}
}

void AELB_DiningTable::HandlePreviewFoodsCommand(const TArray<FString>& Args)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	AELB_HUD* Hud = PC != nullptr ? PC->GetHUD<AELB_HUD>() : nullptr;
	if (World == nullptr || PC == nullptr)
	{
		return;
	}

	const FString Mode = Args.IsEmpty() ? TEXT("1") : Args[0];
	if (Mode.Equals(TEXT("Off"), ESearchCase::IgnoreCase))
	{
		ClearPreviewStage();
		if (Hud != nullptr)
		{
			Hud->SetPreviewBanner(FText::GetEmpty());
		}
		for (TActorIterator<ACameraActor> It(World); It; ++It)
		{
			PC->SetViewTarget(*It);
			break;
		}
		return;
	}

	UDataTable* FoodTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Foods.DT_Foods"));
	if (FoodTable == nullptr)
	{
		return;
	}

	TArray<const FELB_FoodRow*> AllFoods;
	for (const FName RowName : FoodTable->GetRowNames())
	{
		if (const FELB_FoodRow* Row = FoodTable->FindRow<FELB_FoodRow>(RowName, TEXT("PreviewFoods"), false))
		{
			AllFoods.Add(Row);
		}
	}
	if (AllFoods.IsEmpty())
	{
		return;
	}

	if (Mode.Equals(TEXT("Table"), ESearchCase::IgnoreCase))
	{
		ClearPreviewStage();
		const int32 StartIdx = Args.Num() >= 2 ? FMath::Clamp(FCString::Atoi(*Args[1]), 0, AllFoods.Num() - 1) : 0;
		TArray<const FELB_FoodRow*> TableFoods;
		for (int32 Offset = 0; Offset < 4; ++Offset)
		{
			TableFoods.Add(AllFoods[(StartIdx + Offset) % AllFoods.Num()]);
		}
		ServeFoods(TableFoods);
		if (Hud != nullptr)
		{
			Hud->ClearScreen();
			Hud->SetPreviewBanner(FText::FromString(FString::Printf(TEXT("식탁 3D 음식 미리보기 (%d~%d / %d)"), StartIdx + 1, StartIdx + 4, AllFoods.Num())));
		}
		for (TActorIterator<ACameraActor> It(World); It; ++It)
		{
			PC->SetViewTarget(*It);
			break;
		}
		return;
	}

	const int32 PageCount = FMath::DivideAndRoundUp(AllFoods.Num(), 9);
	const int32 Page = FMath::Clamp(FCString::Atoi(*Mode), 1, PageCount);
	const int32 StartIndex = (Page - 1) * 9;
	const int32 EndIndex = FMath::Min(StartIndex + 9, AllFoods.Num());

	ClearPreviewStage();
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* StageActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector(0.0f, 0.0f, -2600.0f), FRotator::ZeroRotator, SpawnParams);
	if (StageActor == nullptr)
	{
		return;
	}
	PreviewStageActor = StageActor;

	USceneComponent* StageRoot = NewObject<USceneComponent>(StageActor, TEXT("StageRoot"));
	StageActor->SetRootComponent(StageRoot);
	StageRoot->SetWorldLocation(FVector(0.0f, 0.0f, -2600.0f));
	StageRoot->RegisterComponent();

	// 어두운 식탁 상판 받침으로 3D 음식 입체감과 그림자를 살린다.
	if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		UStaticMeshComponent* TableBoard = NewObject<UStaticMeshComponent>(StageActor, TEXT("TableBoard"));
		TableBoard->SetupAttachment(StageRoot);
		TableBoard->SetRelativeLocation(FVector(2.0f, 0.0f, -2.5f));
		TableBoard->SetRelativeScale3D(FVector(1.55f, 2.20f, 0.05f));
		TableBoard->SetStaticMesh(CubeMesh);
		TableBoard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TableBoard->RegisterComponent();
	}

	UPointLightComponent* KeyLight = NewObject<UPointLightComponent>(StageActor, TEXT("KeyLight"));
	KeyLight->SetupAttachment(StageRoot);
	KeyLight->SetRelativeLocation(FVector(110.0f, -55.0f, 115.0f));
	KeyLight->SetIntensity(9500.0f);
	KeyLight->SetAttenuationRadius(750.0f);
	KeyLight->RegisterComponent();

	UPointLightComponent* FillLight = NewObject<UPointLightComponent>(StageActor, TEXT("FillLight"));
	FillLight->SetupAttachment(StageRoot);
	FillLight->SetRelativeLocation(FVector(95.0f, 70.0f, 85.0f));
	FillLight->SetIntensity(4200.0f);
	FillLight->SetAttenuationRadius(700.0f);
	FillLight->RegisterComponent();

	UCameraComponent* StageCam = NewObject<UCameraComponent>(StageActor, TEXT("StageCam"));
	StageCam->SetupAttachment(StageRoot);
	StageCam->SetRelativeLocation(FVector(162.0f, 0.0f, 118.0f));
	StageCam->SetRelativeRotation(FRotator(-35.0f, 180.0f, 0.0f));
	StageCam->SetFieldOfView(54.0f);
	StageCam->RegisterComponent();

	for (int32 Idx = StartIndex; Idx < EndIndex; ++Idx)
	{
		const int32 LocalIdx = Idx - StartIndex;
		const int32 Row = LocalIdx / 3;
		const int32 Col = LocalIdx % 3;
		// 카메라가 +X 위에서 -X 아래로 내려다보므로 앞줄(+X)이 화면 아래, 뒷줄(-X)이 화면 위, +Y→-Y가 왼쪽→오른쪽이다.
		const FVector CellPos((Row - 1) * 44.0f + 2.0f, (1 - Col) * 48.0f, 0.0f);

		UStaticMeshComponent* FoodComp = NewObject<UStaticMeshComponent>(StageActor);
		FoodComp->SetupAttachment(StageRoot);
		FoodComp->SetRelativeLocation(CellPos);
		FoodComp->SetRelativeRotation(FRotator(0.0f, -24.0f, 0.0f));
		FoodComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FoodComp->SetCastShadow(true);
		if (UStaticMesh* LoadedFoodMesh = AllFoods[Idx]->FoodMesh.LoadSynchronous())
		{
			FoodComp->SetStaticMesh(LoadedFoodMesh);
		}
		FoodComp->RegisterComponent();

		if (FSlateApplication::IsInitialized() && !IsRunningCommandlet())
		{
			UWidgetComponent* LabelComp = NewObject<UWidgetComponent>(StageActor);
			LabelComp->SetupAttachment(StageRoot);
			LabelComp->SetRelativeLocation(CellPos + FVector(12.0f, 0.0f, -1.2f));
			LabelComp->SetWidgetSpace(EWidgetSpace::Screen);
			LabelComp->SetDrawAtDesiredSize(true);
			LabelComp->SetPivot(FVector2D(0.5f, 0.0f));
			LabelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FText ItemLabel = FText::Format(
				FText::FromStringTable(TEXT("ST_UI"), TEXT("Hud_Food")),
				FText::AsNumber(Idx + 1),
				AllFoods[Idx]->DisplayName);
			LabelComp->SetWidget(UELB_FoodLabelWidget::Create(World, ItemLabel));
			LabelComp->RegisterComponent();
		}
	}

	if (Hud != nullptr)
	{
		Hud->ClearScreen();
		Hud->SetPreviewBanner(FText::FromString(FString::Printf(TEXT("음식 3D 미리보기 %d/%d (%d~%d / %d)"), Page, PageCount, StartIndex + 1, EndIndex, AllFoods.Num())));
	}
	PC->SetViewTarget(StageActor);
}
#endif
