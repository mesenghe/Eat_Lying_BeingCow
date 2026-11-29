#include "ELB_TableViewComponent.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "ELB_DiningTable.h"
#include "ELB_GameMode.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UI/ELB_FoodInfoWidget.h"
#include "UI/ELB_HUD.h"
#include "UI/ELB_TableViewButtonWidget.h"

UELB_TableViewComponent::UELB_TableViewComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

APlayerController* UELB_TableViewComponent::GetPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

void UELB_TableViewComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UUserWidget* Widget : { static_cast<UUserWidget*>(ButtonWidget), static_cast<UUserWidget*>(InfoWidget) })
	{
		if (Widget != nullptr)
		{
			Widget->RemoveFromParent();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UELB_TableViewComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UWorld* World = GetWorld();
	const AELB_GameMode* GameMode = World != nullptr ? World->GetAuthGameMode<AELB_GameMode>() : nullptr;
	const AELB_DiningTable* Table = GameMode != nullptr ? GameMode->GetDiningTable() : nullptr;
	if (Table == nullptr || GetPlayerController() == nullptr || !GetPlayerController()->IsLocalController())
	{
		return;
	}

	if (!GameMode->IsAtTablePhase())
	{
		HideAll();
		return;
	}
	UpdateButton(*Table);
	UpdateFoodInfo(*GameMode, *Table);
}

void UELB_TableViewComponent::ToggleZoom()
{
	const AELB_GameMode* GameMode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AELB_GameMode>() : nullptr;
	if (bZoomed || (GameMode != nullptr && GameMode->IsAtTablePhase()))
	{
		SetZoomed(!bZoomed);
	}
}

// 지금 방 카메라와 같은 쪽에서 다가가므로 방 카메라를 옮겨도 방향이 어색하지 않다.
void UELB_TableViewComponent::SetZoomed(bool bNewZoomed)
{
	APlayerController* PlayerController = GetPlayerController();
	UWorld* World = GetWorld();
	const AELB_GameMode* GameMode = World != nullptr ? World->GetAuthGameMode<AELB_GameMode>() : nullptr;
	const AELB_DiningTable* Table = GameMode != nullptr ? GameMode->GetDiningTable() : nullptr;
	if (PlayerController == nullptr || Table == nullptr || bZoomed == bNewZoomed)
	{
		return;
	}

	if (bNewZoomed)
	{
		RoomViewTarget = PlayerController->GetViewTarget();
		const FVector Eye = PlayerController->PlayerCameraManager->GetCameraLocation();
		const FBoxSphereBounds Bounds = Table->GetMeshComponent()->Bounds;
		const FVector TableTop(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z + Bounds.BoxExtent.Z);
		const FVector CameraLocation = TableTop + (Eye - TableTop).GetSafeNormal() * ZoomDistance;
		const FRotator CameraRotation = (TableTop - CameraLocation).Rotation();
		if (ZoomCamera == nullptr)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ZoomCamera = World->SpawnActor<ACameraActor>(CameraLocation, CameraRotation, SpawnParams);
		}
		if (ZoomCamera == nullptr)
		{
			return;
		}
		ZoomCamera->SetActorLocationAndRotation(CameraLocation, CameraRotation);
		ZoomCamera->GetCameraComponent()->SetFieldOfView(PlayerController->PlayerCameraManager->GetFOVAngle());
		if (const ACameraActor* RoomCamera = Cast<ACameraActor>(RoomViewTarget.Get()))
		{
			ZoomCamera->GetCameraComponent()->bConstrainAspectRatio = RoomCamera->GetCameraComponent()->bConstrainAspectRatio;
			ZoomCamera->GetCameraComponent()->AspectRatio = RoomCamera->GetCameraComponent()->AspectRatio;
		}
		PlayerController->SetViewTargetWithBlend(ZoomCamera, BlendSeconds, VTBlend_Cubic);
	}
	else if (RoomViewTarget.IsValid() && PlayerController->GetViewTarget() == ZoomCamera)
	{
		PlayerController->SetViewTargetWithBlend(RoomViewTarget.Get(), BlendSeconds, VTBlend_Cubic);
	}

	bZoomed = bNewZoomed;
	if (ButtonWidget != nullptr)
	{
		ButtonWidget->SetZoomed(bZoomed);
	}
	World->GetTimerManager().SetTimer(LabelTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		const AELB_GameMode* CurrentGameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>();
		if (CurrentGameMode != nullptr && CurrentGameMode->GetDiningTable() != nullptr)
		{
			CurrentGameMode->GetDiningTable()->ArrangeFoodLabels();
		}
	}), BlendSeconds + 0.05f, false);
}

void UELB_TableViewComponent::UpdateButton(const AELB_DiningTable& Table)
{
	APlayerController* PlayerController = GetPlayerController();
	AELB_HUD* Hud = PlayerController->GetHUD<AELB_HUD>();
	if (ButtonWidget == nullptr && Hud != nullptr)
	{
		ButtonWidget = UELB_TableViewButtonWidget::Create(*Hud);
		ButtonWidget->OnToggle.BindUObject(this, &UELB_TableViewComponent::ToggleZoom);
		ButtonWidget->AddToViewport(4);
		ButtonWidget->SetZoomed(bZoomed);
	}
	if (ButtonWidget == nullptr)
	{
		return;
	}

	const FBoxSphereBounds Bounds = Table.GetMeshComponent()->Bounds;
	FBox2D Area(ForceInit);
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		const FVector Sign((Corner & 1) ? 1.0 : -1.0, (Corner & 2) ? 1.0 : -1.0, (Corner & 4) ? 1.0 : -1.0);
		FVector2D Screen;
		if (PlayerController->ProjectWorldLocationToScreen(Bounds.Origin + Sign * Bounds.BoxExtent, Screen))
		{
			Area += Screen;
		}
	}
	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PlayerController->GetViewportSize(ViewportX, ViewportY);
	if (!Area.bIsValid || ViewportX <= 0)
	{
		return;
	}

	// 이름표가 펼쳐지는 음식 높이를 피해 식탁 다리 쪽 오른쪽에 두고, 가까이 볼 때는 화면 안쪽에 붙인다.
	const float Scale = UWidgetLayoutLibrary::GetViewportScale(this);
	const FVector2D Size = ButtonWidget->GetDesiredSize() * Scale;
	const FVector2D Position(FMath::Min(Area.Max.X + 16.0, ViewportX - Size.X - 32.0), FMath::Min(Area.Max.Y - Size.Y, ViewportY - Size.Y - 32.0));
	ButtonWidget->SetPositionInViewport(Position, true);
	ButtonWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UELB_TableViewComponent::UpdateFoodInfo(const AELB_GameMode& GameMode, const AELB_DiningTable& Table)
{
	APlayerController* PlayerController = GetPlayerController();
	if (InfoWidget == nullptr)
	{
		if (AELB_HUD* Hud = PlayerController->GetHUD<AELB_HUD>())
		{
			InfoWidget = UELB_FoodInfoWidget::Create(*Hud);
			InfoWidget->AddToViewport(6);
		}
	}
	if (InfoWidget == nullptr)
	{
		return;
	}

	FHitResult Hit;
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PlayerController->GetViewportSize(ViewportX, ViewportY);
	FName RowName;
	const FELB_FoodRow* Food = nullptr;
	if (PlayerController->GetMousePosition(MouseX, MouseY) && PlayerController->GetHitResultUnderCursor(ECC_Visibility, false, Hit) && Hit.GetActor() == &Table)
	{
		Food = GameMode.GetServedFood(Table.FindFoodSlotIndex(Hit.GetComponent()), RowName);
	}

	if (Food != nullptr)
	{
		InfoWidget->ShowFood(RowName, *Food, FVector2D(MouseX, MouseY), FVector2D(ViewportX, ViewportY));
	}
	else
	{
		InfoWidget->HideFood();
	}
}

void UELB_TableViewComponent::HideAll()
{
	SetZoomed(false);
	if (ButtonWidget != nullptr)
	{
		ButtonWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (InfoWidget != nullptr)
	{
		InfoWidget->HideFood();
	}
}
