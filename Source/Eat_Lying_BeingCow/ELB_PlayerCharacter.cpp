#include "ELB_PlayerCharacter.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ELB_DiningTable.h"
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
}

// 캡슐 중심을 기준으로 머리가 큰 장난감 비율의 몸을 만든다. 캐릭터 앞쪽은 +X다.
AELB_PlayerCharacter::AELB_PlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(GetCapsuleComponent());

	Torso = CreatePart(TEXT("Torso"), BodyRoot, FVector(0.0f, 0.0f, -14.0f), FVector(28.0f, 44.0f, 56.0f));
	Head = CreatePart(TEXT("Head"), BodyRoot, FVector(0.0f, 0.0f, 40.0f), FVector(50.0f, 50.0f, 50.0f));
	EyeLeft = CreatePart(TEXT("EyeLeft"), BodyRoot, FVector(22.0f, -10.0f, 45.0f), FVector(8.0f, 8.0f, 8.0f));
	EyeRight = CreatePart(TEXT("EyeRight"), BodyRoot, FVector(22.0f, 10.0f, 45.0f), FVector(8.0f, 8.0f, 8.0f));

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
		GameMode->OnFoodEaten.AddUObject(this, &AELB_PlayerCharacter::HandleFoodEaten);
		GameMode->OnLieDownConfirmed.AddUObject(this, &AELB_PlayerCharacter::HandleLieDownConfirmed);
		GameMode->OnMealStarted.AddUObject(this, &AELB_PlayerCharacter::HandleMealStarted);
	}
}

void AELB_PlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AELB_GameMode* GameMode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AELB_GameMode>() : nullptr)
	{
		GameMode->OnFoodEaten.RemoveAll(this);
		GameMode->OnLieDownConfirmed.RemoveAll(this);
		GameMode->OnMealStarted.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AELB_PlayerCharacter::SetLieTarget(AELB_RoomObject* Target)
{
	LieTarget = Target;
}

// 음식을 클릭하면 먹기는 바로 처리되지만, 동작은 식탁 앞에 도착해 멈춘 뒤에 보여 준다.
void AELB_PlayerCharacter::HandleFoodEaten()
{
	++PendingEatCount;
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
	PendingEatCount = 0;

	const FTransform LieTransform = LieTarget->GetLieTransform();
	const FVector Forward = LieTransform.GetRotation().GetForwardVector();
	const FRotator LyingRotation = FRotationMatrix::MakeFromXZ(FVector::UpVector, Forward).Rotator();
	const FVector LyingLocation = LieTransform.GetLocation() + FVector::UpVector * LyingLift + Forward * BodyCenterBelowRoot;
	BodyRoot->SetWorldLocationAndRotation(LyingLocation, LyingRotation);

	if (AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>())
	{
		GameMode->NotifyPlayerLaidDown();
	}
}

void AELB_PlayerCharacter::StandUp()
{
	Pose = EPose::Standing;
	BodyRoot->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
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
		// 누운 뒤 다른 곳을 클릭해 걸어가면 일어난다.
		if (Speed > 50.0f)
		{
			StandUp();
		}
		break;

	case EPose::Standing:
		break;
	}

	UpdateLimbs(DeltaSeconds);
}

// 걷는 속도에 맞춰 팔다리를 반대로 흔든다. 먹는 중에는 오른팔을 입으로 가져간다. 누워 있으면 팔다리를 곧게 편다.
void AELB_PlayerCharacter::UpdateLimbs(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();
	EatTimeLeft = FMath::Max(0.0f, EatTimeLeft - DeltaSeconds);

	// 멈춰 서 있고 이전 동작이 끝났으면 쌓인 먹기 동작을 하나 시작한다.
	if (PendingEatCount > 0 && EatTimeLeft <= 0.0f && Speed < 10.0f && Pose == EPose::Standing)
	{
		--PendingEatCount;
		EatTimeLeft = EatDuration;

		// 식탁 가까이에 있으면 식탁 쪽으로 돌아서 먹는다.
		for (TActorIterator<AELB_DiningTable> It(GetWorld()); It; ++It)
		{
			const FVector ToTable = It->GetActorLocation() - GetActorLocation();
			if (ToTable.Size2D() <= FaceTableDistance)
			{
				SetActorRotation(FRotator(0.0f, ToTable.Rotation().Yaw, 0.0f));
			}
			break;
		}
	}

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
	if (EatTimeLeft > 0.0f)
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
