#include "ELB_PlayerCharacter.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "ELB_DiningTable.h"
#include "ELB_CowPartMeshComponent.h"
#include "ELB_GameMode.h"
#include "ELB_RoomObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// 기본 도형 메시는 한 변(지름)이 100cm다. 원하는 크기를 이 값으로 나눠 배율을 만든다.
	constexpr float BasicShapeSize = 100.0f;

	// 누웠을 때 몸통 두께의 절반만큼 가구 위로 띄우고, 몸 중심(캡슐 중심보다 아래)을 가구 가운데에 맞춘다.
	constexpr float LyingLift = 16.0f;
	constexpr float BodyCenterBelowRoot = 15.0f;

	const FVector TorsoLocation(0.0f, 0.0f, -14.0f);
	const FVector TorsoSize(28.0f, 44.0f, 56.0f);

	// 오른쪽(+Y) 눈 기준 위치. 왼쪽 눈은 Y를 뒤집는다.
	const FVector EyeLocation(22.0f, 10.0f, 45.0f);
	const FVector OpenEyeSize(8.0f, 8.0f, 8.0f);

	// 감은 눈은 멀리 있는 방 카메라에서도 보이도록 뜬 눈보다 넓은 막대다. 둥근 머리 면을 따라 돌린다.
	const FVector ClosedEyeSize(3.0f, 14.0f, 3.5f);
	constexpr float ClosedEyeYaw = 24.0f;
}

// 캡슐 중심을 기준으로 머리가 큰 장난감 비율의 몸을 만든다. 캐릭터 앞쪽은 +X다.
AELB_PlayerCharacter::AELB_PlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(GetCapsuleComponent());

	Torso = CreatePart(TEXT("Torso"), BodyRoot, TorsoLocation, TorsoSize);
	Head = CreatePart(TEXT("Head"), BodyRoot, FVector(0.0f, 0.0f, 40.0f), FVector(50.0f, 50.0f, 50.0f));
	EyeLeft = CreatePart(TEXT("EyeLeft"), BodyRoot, EyeLocation * FVector(1.0f, -1.0f, 1.0f), OpenEyeSize);
	EyeRight = CreatePart(TEXT("EyeRight"), BodyRoot, EyeLocation, OpenEyeSize);

	ShoulderLeft = CreateJoint(TEXT("ShoulderLeft"), BodyRoot, FVector(0.0f, -28.0f, 10.0f));
	ShoulderRight = CreateJoint(TEXT("ShoulderRight"), BodyRoot, FVector(0.0f, 28.0f, 10.0f));
	ArmLeft = CreatePart(TEXT("ArmLeft"), ShoulderLeft, FVector(0.0f, 0.0f, -22.0f), FVector(12.0f, 12.0f, 44.0f));
	ArmRight = CreatePart(TEXT("ArmRight"), ShoulderRight, FVector(0.0f, 0.0f, -22.0f), FVector(12.0f, 12.0f, 44.0f));

	HipLeft = CreateJoint(TEXT("HipLeft"), BodyRoot, FVector(0.0f, -11.0f, -42.0f));
	HipRight = CreateJoint(TEXT("HipRight"), BodyRoot, FVector(0.0f, 11.0f, -42.0f));
	LegLeft = CreatePart(TEXT("LegLeft"), HipLeft, FVector(0.0f, 0.0f, -26.0f), FVector(16.0f, 16.0f, 52.0f));
	LegRight = CreatePart(TEXT("LegRight"), HipRight, FVector(0.0f, 0.0f, -26.0f), FVector(16.0f, 16.0f, 52.0f));

	// 템플릿에서 물려받은 스켈레탈 메시는 쓰지 않는다.
	GetMesh()->SetVisibility(false);
}

UStaticMeshComponent* AELB_PlayerCharacter::CreatePart(FName Name, USceneComponent* Parent, const FVector& Location, const FVector& Size)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Parent);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(Size / BasicShapeSize);
	// 몸은 보이기만 하고 클릭·이동 충돌은 캡슐이 맡는다.
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCanEverAffectNavigation(false);
	return Part;
}

USceneComponent* AELB_PlayerCharacter::CreateJoint(FName Name, USceneComponent* Parent, const FVector& Location)
{
	USceneComponent* Joint = CreateDefaultSubobject<USceneComponent>(Name);
	Joint->SetupAttachment(Parent);
	Joint->SetRelativeLocation(Location);
	return Joint;
}

void AELB_PlayerCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPartLook(Torso, BoxMesh, ShirtColor);
	ApplyPartLook(Head, BallMesh, SkinColor);
	ApplyPartLook(EyeLeft, BallMesh, EyeColor);
	ApplyPartLook(EyeRight, BallMesh, EyeColor);
	ApplyPartLook(ArmLeft, BoxMesh, SkinColor);
	ApplyPartLook(ArmRight, BoxMesh, SkinColor);
	ApplyPartLook(LegLeft, BoxMesh, PantsColor);
	ApplyPartLook(LegRight, BoxMesh, PantsColor);
}

// 머티리얼이 지정되지 않았으면 메시 기본 머티리얼로 보인다.
void AELB_PlayerCharacter::ApplyPartLook(UStaticMeshComponent* Part, UStaticMesh* PartMesh, const FLinearColor& Color)
{
	Part->SetStaticMesh(PartMesh);
	if (ColorMaterial != nullptr)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(ColorMaterial, this);
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Part->SetMaterial(0, Material);
	}
}

USceneComponent* AELB_PlayerCharacter::GetHeadComponent() const
{
	return Head;
}

USceneComponent* AELB_PlayerCharacter::GetTorsoComponent() const
{
	return Torso;
}

void AELB_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>())
	{
		GameMode->OnFoodPicked.AddUObject(this, &AELB_PlayerCharacter::HandleFoodPicked);
		GameMode->OnLieDownConfirmed.AddUObject(this, &AELB_PlayerCharacter::HandleLieDownConfirmed);
		GameMode->OnMealStarted.AddUObject(this, &AELB_PlayerCharacter::HandleMealStarted);
	}
}

void AELB_PlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AELB_GameMode* GameMode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AELB_GameMode>() : nullptr)
	{
		GameMode->OnFoodPicked.RemoveAll(this);
		GameMode->OnLieDownConfirmed.RemoveAll(this);
		GameMode->OnMealStarted.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AELB_PlayerCharacter::SetLieTarget(AELB_RoomObject* Target)
{
	LieTarget = Target;
}

// 음식을 고르면 식탁으로 걸어간다. 이미 식탁 앞이면 그 자리에서 먹으므로 움직이지 않는다.
void AELB_PlayerCharacter::HandleFoodPicked()
{
	const AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>();
	if (GameMode != nullptr && GameMode->GetDiningTable() != nullptr && !IsAtTable())
	{
		UAIBlueprintHelperLibrary::SimpleMoveToLocation(GetController(), GameMode->GetDiningTable()->GetArrivalLocation());
	}
}

bool AELB_PlayerCharacter::IsAtTable() const
{
	const AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>();
	const AELB_DiningTable* Table = GameMode != nullptr ? GameMode->GetDiningTable() : nullptr;
	return Table != nullptr && FVector::Dist2D(GetActorLocation(), Table->GetArrivalLocation()) <= EatArriveDistance;
}

void AELB_PlayerCharacter::UpdateEating(float DeltaSeconds)
{
	AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>();
	if (GameMode == nullptr)
	{
		return;
	}

	if (EatingSlotIndex != INDEX_NONE)
	{
		EatTimeLeft = FMath::Max(0.0f, EatTimeLeft - DeltaSeconds);
		if (EatTimeLeft <= 0.0f)
		{
			const int32 EatenSlotIndex = EatingSlotIndex;
			EatingSlotIndex = INDEX_NONE;
			GameMode->NotifyFoodEaten(EatenSlotIndex);
		}
		return;
	}

	const int32 NextSlotIndex = GameMode->GetNextFoodSlotToEat();
	if (NextSlotIndex == INDEX_NONE || !IsAtTable())
	{
		return;
	}

	// 도착 판정은 걷는 중에 일어나므로 남은 이동을 멈추고 식탁을 본다.
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	const FVector ToTable = GameMode->GetDiningTable()->GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.0f, ToTable.Rotation().Yaw, 0.0f));
	EatingSlotIndex = NextSlotIndex;
	EatTimeLeft = EatDuration;
	GameMode->NotifyEatingStarted();
}

void AELB_PlayerCharacter::HandleLieDownConfirmed()
{
	StartGoingToLie();
}

// 새 끼니가 시작되면 일어나 다음 음식을 먹으러 갈 준비를 한다.
void AELB_PlayerCharacter::HandleMealStarted()
{
	StandUp();
	LieTarget = nullptr;
	EatingSlotIndex = INDEX_NONE;
	EatTimeLeft = 0.0f;
}

// 클릭으로 정해진 가구가 없으면(시간 초과 뒤 자동 진행 등) 가장 가까운 눕기 가구로 간다.
void AELB_PlayerCharacter::StartGoingToLie()
{
	if (LieTarget == nullptr || !LieTarget->CanLieDown())
	{
		LieTarget = nullptr;
		float BestDistance = TNumericLimits<float>::Max();
		for (TActorIterator<AELB_RoomObject> It(GetWorld()); It; ++It)
		{
			const float Distance = FVector::DistSquared2D(It->GetArrivalLocation(), GetActorLocation());
			if (It->CanLieDown() && Distance < BestDistance)
			{
				BestDistance = Distance;
				LieTarget = *It;
			}
		}
	}

	if (LieTarget == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 눕기 가구가 맵에 없어 그 자리에서 눕지 않고 기다립니다."), *GetName());
		return;
	}

	Pose = EPose::GoingToLie;
	StuckSeconds = 0.0f;
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(GetController(), LieTarget->GetArrivalLocation());
}

// 가구의 눕는 지점 앞쪽(+X)으로 머리가 가고 얼굴이 위를 보게 눕힌다.
void AELB_PlayerCharacter::LieDown()
{
	Pose = EPose::Lying;
	EatTimeLeft = 0.0f;
	EatingSlotIndex = INDEX_NONE;
	LyingSeconds = 0.0f;

	// 도착 판정은 걷는 중에 일어나므로 캡슐이 누운 몸을 끌고 가지 않게 남은 이동을 멈춘다.
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	UE_LOG(LogTemp, Log, TEXT("%s: %s에 누웠습니다."), *GetName(), *LieTarget->GetName());

	const FTransform LieTransform = LieTarget->GetLieTransform();
	const FVector Forward = LieTransform.GetRotation().GetForwardVector();
	const FRotator LyingRotation = FRotationMatrix::MakeFromXZ(FVector::UpVector, Forward).Rotator();
	const FVector LyingLocation = LieTransform.GetLocation() + FVector::UpVector * LyingLift + Forward * BodyCenterBelowRoot;
	BodyRoot->SetWorldLocationAndRotation(LyingLocation, LyingRotation);
	SetSleeping(true);

	if (AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>())
	{
		GameMode->NotifyPlayerLaidDown();
	}
}

void AELB_PlayerCharacter::StandUp()
{
	if (Pose == EPose::Lying)
	{
		UE_LOG(LogTemp, Log, TEXT("%s: 일어났습니다(누운 지 %.1f초)."), *GetName(), LyingSeconds);
	}
	Pose = EPose::Standing;
	BodyRoot->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	SetSleeping(false);
}

// 눈의 메시와 크기만 바꾸고 색 머티리얼은 그대로 쓴다. 깨면 숨쉬기로 바뀐 몸통도 되돌린다.
void AELB_PlayerCharacter::SetSleeping(bool bSleeping)
{
	const float Yaw = bSleeping ? ClosedEyeYaw : 0.0f;
	EyeLeft->SetRelativeRotation(FRotator(0.0f, -Yaw, 0.0f));
	EyeRight->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
	for (UStaticMeshComponent* Eye : { EyeLeft.Get(), EyeRight.Get() })
	{
		Eye->SetStaticMesh(bSleeping ? BoxMesh : BallMesh);
		Eye->SetRelativeScale3D((bSleeping ? ClosedEyeSize : OpenEyeSize) / BasicShapeSize);
	}

	if (!bSleeping)
	{
		Torso->SetRelativeLocation(TorsoLocation);
		Torso->SetRelativeScale3D(TorsoSize / BasicShapeSize);
	}
}

// 누우면 몸 앞쪽(+X)이 위다. 등이 가구에 붙어 있도록 두꺼워진 만큼의 절반을 앞으로 옮긴다.
void AELB_PlayerCharacter::UpdateBreathing()
{
	const float Inhale = (1.0f - FMath::Cos(LyingSeconds / BreathSeconds * 2.0f * PI)) * 0.5f;
	const float ExtraThickness = TorsoSize.X * BreathAmount * Inhale;
	Torso->SetRelativeLocation(TorsoLocation + FVector(ExtraThickness * 0.5f, 0.0f, 0.0f));
	Torso->SetRelativeScale3D((TorsoSize + FVector(ExtraThickness, 0.0f, 0.0f)) / BasicShapeSize);
}

void AELB_PlayerCharacter::PrepareForEnding(const FVector& FloorLocation, float FacingYaw)
{
	if (AController* MyController = GetController())
	{
		MyController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	EatTimeLeft = 0.0f;
	EatingSlotIndex = INDEX_NONE;
	StandUp();
	HipLeft->SetRelativeRotation(FRotator::ZeroRotator);
	HipRight->SetRelativeRotation(FRotator::ZeroRotator);
	ShoulderLeft->SetRelativeRotation(FRotator::ZeroRotator);
	ShoulderRight->SetRelativeRotation(FRotator::ZeroRotator);

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SetActorLocationAndRotation(FloorLocation + FVector(0.0f, 0.0f, HalfHeight), FRotator(0.0f, FacingYaw, 0.0f));
}

void AELB_PlayerCharacter::HideNeutralCowParts()
{
	TInlineComponentArray<UELB_CowPartMeshComponent*> PartComps(this);
	for (UELB_CowPartMeshComponent* Comp : PartComps)
	{
		if (Comp != nullptr)
		{
			Comp->SetHiddenInGame(true);
		}
	}
}

void AELB_PlayerCharacter::ShowNeutralCowPartsUpTo(int32 StageCount)
{
	TInlineComponentArray<UELB_CowPartMeshComponent*> PartComps(this);
	for (UELB_CowPartMeshComponent* Comp : PartComps)
	{
		if (Comp != nullptr)
		{
			Comp->SetHiddenInGame(static_cast<int32>(Comp->GetPart()) >= StageCount);
		}
	}
}

void AELB_PlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Speed = GetVelocity().Size2D();
	switch (Pose)
	{
	case EPose::GoingToLie:
		if (LieTarget != nullptr && FVector::Dist2D(GetActorLocation(), LieTarget->GetArrivalLocation()) <= LieArriveDistance)
		{
			LieDown();
		}
		else
		{
			StuckSeconds = Speed < 5.0f ? StuckSeconds + DeltaSeconds : 0.0f;
			if (StuckSeconds > 1.0f && LieTarget != nullptr)
			{
				LieDown();
			}
		}
		break;

	case EPose::Lying:
		LyingSeconds += DeltaSeconds;
		UpdateBreathing();
		break;

	case EPose::Standing:
		UpdateEating(DeltaSeconds);
		break;
	}

	UpdateLimbs(DeltaSeconds);
}

// 걷는 속도에 맞춰 팔다리를 반대로 흔든다. 먹는 중에는 오른팔을 입으로 가져간다. 누워 있으면 팔다리를 곧게 편다.
void AELB_PlayerCharacter::UpdateLimbs(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();

	float Swing = 0.0f;
	if (Pose != EPose::Lying)
	{
		WalkPhase += DeltaSeconds * Speed * 0.04f;
		Swing = FMath::Sin(WalkPhase) * WalkSwingDegrees * FMath::Clamp(Speed / 250.0f, 0.0f, 1.0f);
	}

	HipLeft->SetRelativeRotation(FRotator(Swing, 0.0f, 0.0f));
	HipRight->SetRelativeRotation(FRotator(-Swing, 0.0f, 0.0f));
	ShoulderLeft->SetRelativeRotation(FRotator(-Swing, 0.0f, 0.0f));

	float RightArmPitch = Swing;
	if (EatingSlotIndex != INDEX_NONE)
	{
		// 팔을 앞으로 들어 올려(양수 피치가 앞쪽) 입 근처에서 오물오물 흔든다.
		const float EatProgress = 1.0f - EatTimeLeft / EatDuration;
		RightArmPitch = 130.0f + FMath::Sin(EatProgress * PI * 8.0f) * 12.0f;
	}
	ShoulderRight->SetRelativeRotation(FRotator(RightArmPitch, 0.0f, 0.0f));

	// 걸을 때 몸이 살짝 통통 튄다.
	if (Pose != EPose::Lying)
	{
		BodyRoot->SetRelativeLocation(FVector(0.0f, 0.0f, FMath::Abs(FMath::Sin(WalkPhase)) * 3.0f * FMath::Clamp(Speed / 250.0f, 0.0f, 1.0f)));
	}
}
