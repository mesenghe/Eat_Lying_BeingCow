#include "ELB_PlayerController.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "ELB_DiningTable.h"
#include "ELB_GameMode.h"
#include "ELB_PlayerCharacter.h"
#include "ELB_RoomObject.h"
#include "ELB_TableViewComponent.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NavigationSystem.h"
#include "UI/ELB_HUD.h"

namespace
{
	// 클릭한 가구와 부위를 게임 모드에 전달한다. 지금 먹을 수 있는지, 누울 수 있는지는 게임 모드가 판단한다.
	void ReportClickToGameMode(const UWorld* World, AELB_RoomObject& RoomObject, const FHitResult& HitResult)
	{
		AELB_GameMode* GameMode = World != nullptr ? World->GetAuthGameMode<AELB_GameMode>() : nullptr;
		if (GameMode == nullptr)
		{
			UE_LOG(LogTemp, Warning, TEXT("게임 모드가 ELB_GameMode를 부모로 하지 않아 먹기·눕기를 처리할 수 없습니다."));
			return;
		}

		if (AELB_DiningTable* DiningTable = Cast<AELB_DiningTable>(&RoomObject))
		{
			const int32 FoodSlotIndex = DiningTable->FindFoodSlotIndex(HitResult.GetComponent());
			if (FoodSlotIndex != INDEX_NONE)
			{
				GameMode->TryPickFood(*DiningTable, FoodSlotIndex);
			}
			return;
		}

		if (RoomObject.CanLieDown())
		{
			// 눕기가 확정되면 캐릭터가 이 가구에 눕도록 먼저 알려 준다.
			const APlayerController* PlayerController = World->GetFirstPlayerController();
			if (AELB_PlayerCharacter* Character = PlayerController != nullptr ? Cast<AELB_PlayerCharacter>(PlayerController->GetPawn()) : nullptr)
			{
				Character->SetLieTarget(&RoomObject);
			}
			GameMode->TryLieDown();
		}
	}
}

// 플레이 중 마우스 커서가 계속 보이게 한다.
AELB_PlayerController::AELB_PlayerController()
{
	bShowMouseCursor = true;
	TableViewComponent = CreateDefaultSubobject<UELB_TableViewComponent>(TEXT("TableViewComponent"));
}

// 커서가 클릭 중에도 사라지지 않게 입력 모드를 정하고 입력 매핑을 등록한다.
void AELB_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (ClickMappingContext == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: ClickMappingContext가 지정되지 않았습니다."), *GetName());
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		InputSubsystem->AddMappingContext(ClickMappingContext, 0);
	}
}

// 버튼을 누른 순간 한 번만 처리되도록 Started 이벤트에 클릭을 연결한다.
void AELB_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindKey(EatenListKey, IE_Pressed, this, &AELB_PlayerController::HandleToggleEatenList);

	if (ClickAction == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: ClickAction이 지정되지 않았습니다."), *GetName());
		return;
	}

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInput->BindAction(ClickAction, ETriggerEvent::Started, this, &AELB_PlayerController::HandleClick);
	}
}

// 커서 아래 액터가 가구일 때만 먹기·눕기를 게임 모드에 알리고 이동 명령을 내린다. 이동 중 새 명령은 이전 목적지를 대체한다.
void AELB_PlayerController::HandleClick()
{
	const AELB_PlayerCharacter* PlayerCharacter = GetPawn<AELB_PlayerCharacter>();
	if (PlayerCharacter != nullptr && !PlayerCharacter->CanAcceptRoomClick())
	{
		return;
	}

	FHitResult HitResult;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, HitResult))
	{
		return;
	}

	AELB_RoomObject* RoomObject = Cast<AELB_RoomObject>(HitResult.GetActor());
	if (RoomObject == nullptr)
	{
		UE_LOG(LogTemp, Log, TEXT("%s: 클릭한 대상이 가구가 아니어서 무시합니다 (%s)."), *GetName(), *GetNameSafe(HitResult.GetActor()));
		return;
	}

	// 고른 음식을 다 먹기 전에는 식탁만 클릭할 수 있다. 침대·소파로 새면 식탁에 들르지 못한다.
	const AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>();
	if (GameMode != nullptr && GameMode->GetNextFoodSlotToEat() != INDEX_NONE && !RoomObject->IsA<AELB_DiningTable>())
	{
		UE_LOG(LogTemp, Log, TEXT("%s: 고른 음식을 먹기 전이라 %s 클릭을 무시합니다."), *GetName(), *RoomObject->GetName());
		return;
	}

	// 고르기와 눕기는 클릭한 순간에 정해지므로, 이동 가능 여부와 상관없이 먼저 알린다.
	ReportClickToGameMode(GetWorld(), *RoomObject, HitResult);

	// 먹을 음식이 있으면 식탁까지 걷기와 멈춤은 캐릭터가 맡는다.
	if (GameMode != nullptr && GameMode->GetNextFoodSlotToEat() != INDEX_NONE)
	{
		return;
	}

	// 길찾기 데이터가 없으면 이동 명령이 조용히 무시되므로 원인을 로그로 남긴다.
	const UNavigationSystemV1* NavigationSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (NavigationSystem == nullptr || NavigationSystem->GetDefaultNavDataInstance() == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 맵에 길찾기 데이터(RecastNavMesh)가 없어 %s(으)로 이동할 수 없습니다."), *GetName(), *RoomObject->GetName());
		return;
	}

	const APawn* ControlledPawn = GetPawn();
	if (ControlledPawn == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 조종 중인 캐릭터가 없어 이동할 수 없습니다."), *GetName());
		return;
	}

	// 출발점이나 도착점이 길찾기 영역 밖이면 이동 명령이 조용히 실패하므로 어느 쪽인지 로그로 남긴다.
	const FVector StartLocation = ControlledPawn->GetActorLocation();
	const FVector ArrivalLocation = RoomObject->GetArrivalLocation();
	FNavLocation ProjectedLocation;
	const bool bStartOnNavigation = NavigationSystem->ProjectPointToNavigation(StartLocation, ProjectedLocation);
	const bool bArrivalOnNavigation = NavigationSystem->ProjectPointToNavigation(ArrivalLocation, ProjectedLocation);
	if (!bStartOnNavigation || !bArrivalOnNavigation)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 길찾기 영역 밖이라 이동할 수 없습니다. 출발점 %s (%s), 도착점 %s (%s)"),
			*GetName(),
			*StartLocation.ToCompactString(), bStartOnNavigation ? TEXT("영역 안") : TEXT("영역 밖"),
			*ArrivalLocation.ToCompactString(), bArrivalOnNavigation ? TEXT("영역 안") : TEXT("영역 밖"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("%s: %s의 도착 지점으로 이동합니다."), *GetName(), *RoomObject->GetName());
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, ArrivalLocation);
}

void AELB_PlayerController::HandleToggleEatenList()
{
	if (AELB_HUD* Hud = GetHUD<AELB_HUD>())
	{
		Hud->ToggleEatenList();
	}
}
