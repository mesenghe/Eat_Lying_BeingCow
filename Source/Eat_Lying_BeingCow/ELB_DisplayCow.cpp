#include "ELB_DisplayCow.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ELB_GameMode.h"
#include "ELB_PlayerCharacter.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Texture.h"
#include "TimerManager.h"
#include "UI/ELB_HUD.h"

AELB_DisplayCow::AELB_DisplayCow()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(SceneRoot);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(VisualRoot);
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BaseMesh->SetGenerateOverlapEvents(false);
	BaseMesh->SetCanEverAffectNavigation(false);

	DetailMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DetailMesh"));
	DetailMesh->SetupAttachment(VisualRoot);
	DetailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DetailMesh->SetGenerateOverlapEvents(false);
	DetailMesh->SetCanEverAffectNavigation(false);

	PreviewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PreviewCamera"));
	PreviewCamera->SetupAttachment(SceneRoot);
	const FVector CamLocation(225.0f, 180.0f, 128.0f);
	const FVector LookTarget(8.0f, 0.0f, 62.0f);
	PreviewCamera->SetRelativeLocation(CamLocation);
	PreviewCamera->SetRelativeRotation(UKismetMathLibrary::FindLookAtRotation(CamLocation, LookTarget));
	PreviewCamera->SetFieldOfView(54.0f);
}

void AELB_DisplayCow::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	BaseMesh->SetStaticMesh(BaseCowMesh);
	DetailMesh->SetStaticMesh(DetailCowMesh);
	SetCowCategory(Category);
}

void AELB_DisplayCow::BeginPlay()
{
	Super::BeginPlay();
	SetCowCategory(Category);
}

// 소 데이터를 찾아 외형을 입히고, 데이터가 아직 없으면 기본 메시만 유지한다.
bool AELB_DisplayCow::SetCowCategory(EELB_CowCategory InCategory)
{
	Category = InCategory;
	const FELB_CowRow* Row = FindCowRow(InCategory);
	if (Row == nullptr)
	{
		ClearPartComponents();
		return false;
	}

	ApplyCowRow(*Row);
	return true;
}

namespace
{
	// 품종 머티리얼에서 CoatColor 벡터 파라미터를 읽는다.
	FLinearColor ReadCoatColor(UMaterialInterface* Material)
	{
		FLinearColor Color = FLinearColor::White;
		if (Material != nullptr)
		{
			Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("CoatColor")), Color);
		}
		return Color;
	}

	// 품종 머티리얼에서 CoatTexture 텍스처 파라미터를 읽는다.
	UTexture* ReadCoatTexture(UMaterialInterface* Material)
	{
		UTexture* Texture = nullptr;
		if (Material != nullptr)
		{
			Material->GetTextureParameterValue(FMaterialParameterInfo(TEXT("CoatTexture")), Texture);
		}
		return Texture;
	}
}

// 기본 메시에 털 머티리얼과 크기 배율을 적용하고, 품종 파츠 메시들을 새로 붙인다.
void AELB_DisplayCow::ApplyCowRow(const FELB_CowRow& Row)
{
	bIsHybrid = false;
	bIsGolden = false;
	Category = Row.Category;
	BaseMesh->SetStaticMesh(BaseCowMesh);
	DetailMesh->SetStaticMesh(DetailCowMesh);

	UMaterialInterface* LoadedCoat = Row.CoatMaterial.LoadSynchronous();
	if (LoadedCoat != nullptr)
	{
		BaseMesh->SetMaterial(0, LoadedCoat);
	}

	const float ClampedScale = FMath::Clamp(Row.BodyScale, 0.5f, 2.5f);
	VisualRoot->SetRelativeScale3D(FVector(ClampedScale));

	ClearPartComponents();

	for (int32 Index = 0; Index < Row.PartMeshes.Num(); ++Index)
	{
		UStaticMesh* PartMesh = Row.PartMeshes[Index].LoadSynchronous();
		if (PartMesh == nullptr)
		{
			continue;
		}

		const FName CompName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("BreedPart_%d"), Index));
		UStaticMeshComponent* PartComp = NewObject<UStaticMeshComponent>(this, CompName, RF_Transient);
		PartComp->SetupAttachment(VisualRoot);
		PartComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PartComp->SetGenerateOverlapEvents(false);
		PartComp->SetCanEverAffectNavigation(false);
		PartComp->SetStaticMesh(PartMesh);

		if (LoadedCoat != nullptr && CoatSlotMaterial != nullptr && PartMesh->GetMaterial(0) == CoatSlotMaterial)
		{
			PartComp->SetMaterial(0, LoadedCoat);
		}

		if (VisualRoot->IsRegistered())
		{
			PartComp->RegisterComponent();
		}
		PartComponents.Add(PartComp);
	}
}

// 왼쪽 반(Y<=0)은 1위 소의 털·파츠, 오른쪽 반(Y>=0)은 2위 소의 털·파츠가 보이도록 반반 외형을 구성한다.
bool AELB_DisplayCow::SetHybridCategories(EELB_CowCategory PrimaryCategory, EELB_CowCategory SecondaryCategory)
{
	const FELB_CowRow* PrimaryPtr = FindCowRow(PrimaryCategory);
	if (PrimaryPtr == nullptr)
	{
		return false;
	}
	const FELB_CowRow PrimaryRow = *PrimaryPtr;

	const FELB_CowRow* SecondaryPtr = FindCowRow(SecondaryCategory);
	if (SecondaryPtr == nullptr)
	{
		return false;
	}
	const FELB_CowRow SecondaryRow = *SecondaryPtr;

	Category = PrimaryCategory;
	SecondHybridCategory = SecondaryCategory;
	bIsHybrid = true;
	bIsGolden = false;

	BaseMesh->SetStaticMesh(BaseCowMesh);
	DetailMesh->SetStaticMesh(DetailCowMesh);

	const float BlendedScale = FMath::Clamp(0.5f * (PrimaryRow.BodyScale + SecondaryRow.BodyScale), 0.5f, 2.5f);
	VisualRoot->SetRelativeScale3D(FVector(BlendedScale));

	UMaterialInterface* CoatA = PrimaryRow.CoatMaterial.LoadSynchronous();
	UMaterialInterface* CoatB = SecondaryRow.CoatMaterial.LoadSynchronous();
	const FLinearColor ColorA = ReadCoatColor(CoatA);
	const FLinearColor ColorB = ReadCoatColor(CoatB);
	UTexture* TexA = ReadCoatTexture(CoatA);
	UTexture* TexB = ReadCoatTexture(CoatB);

	const FVector RightDir = GetActorRightVector();
	const FLinearColor SplitAxisColor(RightDir.X, RightDir.Y, RightDir.Z, 0.0f);

	if (HybridCoatMaterial != nullptr)
	{
		UMaterialInstanceDynamic* BodyMID = UMaterialInstanceDynamic::Create(HybridCoatMaterial, this);
		BodyMID->SetVectorParameterValue(TEXT("SplitAxis"), SplitAxisColor);
		BodyMID->SetVectorParameterValue(TEXT("CoatColorA"), ColorA);
		BodyMID->SetVectorParameterValue(TEXT("CoatColorB"), ColorB);
		if (TexA != nullptr)
		{
			BodyMID->SetTextureParameterValue(TEXT("CoatTextureA"), TexA);
		}
		if (TexB != nullptr)
		{
			BodyMID->SetTextureParameterValue(TEXT("CoatTextureB"), TexB);
		}
		BaseMesh->SetMaterial(0, BodyMID);
	}
	else if (CoatA != nullptr)
	{
		BaseMesh->SetMaterial(0, CoatA);
	}

	ClearPartComponents();

	auto SpawnHalfParts = [&](const FELB_CowRow& SideRow, const FLinearColor& SideColor, UTexture* SideTex, float KeepSide, const TCHAR* Prefix)
	{
		for (int32 Index = 0; Index < SideRow.PartMeshes.Num(); ++Index)
		{
			UStaticMesh* PartMesh = SideRow.PartMeshes[Index].LoadSynchronous();
			if (PartMesh == nullptr)
			{
				continue;
			}

			const FName CompName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("%s_%d"), Prefix, Index));
			UStaticMeshComponent* PartComp = NewObject<UStaticMeshComponent>(this, CompName, RF_Transient);
			PartComp->SetupAttachment(VisualRoot);
			PartComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PartComp->SetGenerateOverlapEvents(false);
			PartComp->SetCanEverAffectNavigation(false);
			PartComp->SetStaticMesh(PartMesh);

			const bool bIsCoatPart = CoatSlotMaterial != nullptr && PartMesh->GetMaterial(0) == CoatSlotMaterial;
			UMaterialInterface* ParentClipMat = bIsCoatPart ? HybridSideCoatMaterial.Get() : HybridSideVertexMaterial.Get();
			if (ParentClipMat != nullptr)
			{
				UMaterialInstanceDynamic* SideMID = UMaterialInstanceDynamic::Create(ParentClipMat, this);
				SideMID->SetVectorParameterValue(TEXT("SplitAxis"), SplitAxisColor);
				SideMID->SetScalarParameterValue(TEXT("KeepSide"), KeepSide);
				if (bIsCoatPart)
				{
					SideMID->SetVectorParameterValue(TEXT("CoatColor"), SideColor);
					if (SideTex != nullptr)
					{
						SideMID->SetTextureParameterValue(TEXT("CoatTexture"), SideTex);
					}
				}
				PartComp->SetMaterial(0, SideMID);
			}

			if (VisualRoot->IsRegistered())
			{
				PartComp->RegisterComponent();
			}
			PartComponents.Add(PartComp);
		}
	};

	// 왼쪽(-Y, KeepSide=-1)에는 1위 계열 파츠를, 오른쪽(+Y, KeepSide=+1)에는 2위 계열 파츠를 붙인다.
	SpawnHalfParts(PrimaryRow, ColorA, TexA, -1.0f, TEXT("HybridLeftPart"));
	SpawnHalfParts(SecondaryRow, ColorB, TexB, 1.0f, TEXT("HybridRightPart"));
	return true;
}

void AELB_DisplayCow::RefreshHybridSplit()
{
	if (!bIsHybrid)
	{
		return;
	}

	const FVector RightDir = GetActorRightVector();
	const FLinearColor SplitAxisColor(RightDir.X, RightDir.Y, RightDir.Z, 0.0f);
	TArray<UStaticMeshComponent*> Meshes = { BaseMesh };
	for (UStaticMeshComponent* PartComp : PartComponents)
	{
		Meshes.Add(PartComp);
	}
	for (UStaticMeshComponent* MeshComp : Meshes)
	{
		if (UMaterialInstanceDynamic* Material = MeshComp != nullptr ? Cast<UMaterialInstanceDynamic>(MeshComp->GetMaterial(0)) : nullptr)
		{
			Material->SetVectorParameterValue(TEXT("SplitAxis"), SplitAxisColor);
		}
	}
}

// 1위 계열 소의 모양(품종 파츠·크기)을 먼저 구성한 뒤 몸통과 품종 파츠에 황금빛 머티리얼을 입힌다.
bool AELB_DisplayCow::SetGoldenCategory(EELB_CowCategory TargetCategory)
{
	if (!SetCowCategory(TargetCategory))
	{
		return false;
	}

	bIsGolden = true;
	bIsHybrid = false;

	if (GoldenMaterial != nullptr)
	{
		BaseMesh->SetMaterial(0, GoldenMaterial);
		for (UStaticMeshComponent* PartComp : PartComponents)
		{
			if (PartComp != nullptr)
			{
				PartComp->SetMaterial(0, GoldenMaterial);
			}
		}
	}
	return true;
}

UMaterialInterface* AELB_DisplayCow::GetAppliedCoatMaterial() const
{
	return BaseMesh != nullptr ? BaseMesh->GetMaterial(0) : nullptr;
}

float AELB_DisplayCow::GetAppliedBodyScale() const
{
	return VisualRoot != nullptr ? VisualRoot->GetRelativeScale3D().X : 1.0f;
}

void AELB_DisplayCow::ClearPartComponents()
{
	for (UStaticMeshComponent* PartComp : PartComponents)
	{
		if (PartComp != nullptr)
		{
			PartComp->DestroyComponent();
		}
	}
	PartComponents.Reset();
}

const FELB_CowRow* AELB_DisplayCow::FindCowRow(EELB_CowCategory InCategory) const
{
	if (CowTable != nullptr && CowTable->GetRowStruct() == FELB_CowRow::StaticStruct())
	{
		for (const TPair<FName, uint8*>& Pair : CowTable->GetRowMap())
		{
			const FELB_CowRow* Row = reinterpret_cast<const FELB_CowRow*>(Pair.Value);
			if (Row != nullptr && Row->Category == InCategory)
			{
				return Row;
			}
		}
	}

	const UWorld* World = GetWorld();
	const AELB_GameMode* GameMode = World != nullptr ? World->GetAuthGameMode<AELB_GameMode>() : nullptr;
	if (GameMode != nullptr)
	{
		for (const FELB_CowRow& Row : GameMode->GetCowRows())
		{
			if (Row.Category == InCategory)
			{
				CachedFallbackRow = Row;
				return &CachedFallbackRow;
			}
		}
	}
	return nullptr;
}

#if !UE_BUILD_SHIPPING
namespace
{
	// 확인용 명령(ELB.PreviewCow)의 월드별 미리보기 상태.
	struct FCowPreviewState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<AELB_DisplayCow> PreviewActor;
		TWeakObjectPtr<AActor> PreviousViewTarget;
		int32 CurrentIndex = -1;
		FTimerHandle TourTimer;

		void Reset(UWorld* CurrentWorld)
		{
			if (CurrentWorld != nullptr)
			{
				CurrentWorld->GetTimerManager().ClearTimer(TourTimer);
			}
			if (PreviewActor.IsValid())
			{
				PreviewActor->Destroy();
			}
			PreviewActor.Reset();
			PreviousViewTarget.Reset();
			CurrentIndex = -1;
		}
	};

	FCowPreviewState GPreviewState;

	// 미리보기 소를 스폰하거나 재사용하고 지정한 순번의 계열 외형과 안내 문구를 표시한다.
	void ShowPreviewCowAtIndex(UWorld* World, int32 TargetIndex)
	{
		if (World == nullptr)
		{
			return;
		}

		const int32 TotalCount = static_cast<int32>(EELB_CowCategory::Count);
		const int32 SafeIndex = ((TargetIndex % TotalCount) + TotalCount) % TotalCount;
		const EELB_CowCategory TargetCategory = static_cast<EELB_CowCategory>(SafeIndex);

		AELB_GameMode* GameMode = World->GetAuthGameMode<AELB_GameMode>();
		APlayerController* PC = World->GetFirstPlayerController();
		AELB_HUD* Hud = PC != nullptr ? PC->GetHUD<AELB_HUD>() : nullptr;
		if (GameMode == nullptr || PC == nullptr)
		{
			return;
		}

		if (GPreviewState.World.Get() != World)
		{
			GPreviewState = FCowPreviewState();
			GPreviewState.World = World;
		}

		if (!GPreviewState.PreviewActor.IsValid())
		{
			TSubclassOf<AELB_DisplayCow> CowClass = GameMode->GetDisplayCowClass();
			if (CowClass == nullptr)
			{
				UE_LOG(LogTemp, Warning, TEXT("ELB.PreviewCow: BP_ELB_GameMode에 DisplayCowClass가 지정되지 않았습니다."));
				return;
			}

			GPreviewState.PreviousViewTarget = PC->GetViewTarget();

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			// 바닥 중심 근처에서 벽을 등지고 서게 돌려 두어 미리보기 카메라에 방 안쪽이 깔끔하게 잡히게 한다.
			AELB_DisplayCow* Spawned = World->SpawnActor<AELB_DisplayCow>(CowClass, FVector(-80.0f, -80.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), SpawnParams);
			if (Spawned == nullptr)
			{
				return;
			}
			GPreviewState.PreviewActor = Spawned;

			for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
			{
				It->SetActorHiddenInGame(true);
			}
			if (Hud != nullptr && !GameMode->IsRunStarted())
			{
				Hud->ClearScreen();
			}
			PC->SetViewTarget(Spawned);
		}

		GPreviewState.CurrentIndex = SafeIndex;
		GPreviewState.PreviewActor->SetCowCategory(TargetCategory);

		const FText CowDisplay = GameMode->GetCowDisplayText(TargetCategory);
		const FString EnumName = StaticEnum<EELB_CowCategory>()->GetNameStringByValue(SafeIndex);
		const FText Banner = FText::FromString(FString::Printf(TEXT("[%d/%d] %s"), SafeIndex + 1, TotalCount, *CowDisplay.ToString()));
		if (Hud != nullptr)
		{
			Hud->SetPreviewBanner(Banner);
		}

		UE_LOG(LogTemp, Log, TEXT("ELB.PreviewCow: [%d/%d] %s (%s) 표시 — 파츠 %d개, 크기 배율 x%.2f"),
			SafeIndex + 1, TotalCount, *CowDisplay.ToString(), *EnumName,
			GPreviewState.PreviewActor->GetActivePartCount(), GPreviewState.PreviewActor->GetAppliedBodyScale());
	}

	// 미리보기를 종료하고 원래 카메라·캐릭터·화면을 복구한다.
	void StopPreviewCow(UWorld* World)
	{
		if (World == nullptr)
		{
			return;
		}

		APlayerController* PC = World->GetFirstPlayerController();
		AELB_HUD* Hud = PC != nullptr ? PC->GetHUD<AELB_HUD>() : nullptr;
		const AELB_GameMode* GameMode = World->GetAuthGameMode<AELB_GameMode>();

		if (PC != nullptr && GPreviewState.PreviousViewTarget.IsValid())
		{
			PC->SetViewTarget(GPreviewState.PreviousViewTarget.Get());
		}
		for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
		{
			It->SetActorHiddenInGame(false);
		}
		if (Hud != nullptr)
		{
			Hud->SetPreviewBanner(FText::GetEmpty());
			if (GameMode != nullptr && !GameMode->IsRunStarted())
			{
				Hud->ShowTitle();
			}
		}

		GPreviewState.Reset(World);
		UE_LOG(LogTemp, Log, TEXT("ELB.PreviewCow: 미리보기를 종료했습니다."));
	}

	FAutoConsoleCommandWithWorldAndArgs GPreviewCowCommand(
		TEXT("ELB.PreviewCow"),
		TEXT("확인용 결과 소 외형 미리보기. 인자 없음/Next: 다음 소, All [초]: 전체 연속 순회, 계열명(Dairy~Himalaya) 또는 번호: 해당 소, Off: 종료"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			if (World == nullptr)
			{
				return;
			}

			if (GPreviewState.World.Get() != World)
			{
				GPreviewState = FCowPreviewState();
				GPreviewState.World = World;
			}

			const FString Arg = Args.IsEmpty() ? TEXT("Next") : Args[0];
			if (Arg.Equals(TEXT("Off"), ESearchCase::IgnoreCase))
			{
				StopPreviewCow(World);
				return;
			}

			World->GetTimerManager().ClearTimer(GPreviewState.TourTimer);

			if (Arg.Equals(TEXT("All"), ESearchCase::IgnoreCase))
			{
				const float Interval = Args.Num() >= 2 ? FMath::Max(0.2f, FCString::Atof(*Args[1])) : 1.5f;
				ShowPreviewCowAtIndex(World, 0);
				TWeakObjectPtr<UWorld> WeakWorld(World);
				World->GetTimerManager().SetTimer(GPreviewState.TourTimer, FTimerDelegate::CreateLambda([WeakWorld]()
				{
					if (!WeakWorld.IsValid())
					{
						return;
					}
					const int32 Next = GPreviewState.CurrentIndex + 1;
					if (Next >= static_cast<int32>(EELB_CowCategory::Count))
					{
						WeakWorld->GetTimerManager().ClearTimer(GPreviewState.TourTimer);
						return;
					}
					ShowPreviewCowAtIndex(WeakWorld.Get(), Next);
				}), Interval, true);
				return;
			}

			if (Arg.Equals(TEXT("Next"), ESearchCase::IgnoreCase))
			{
				ShowPreviewCowAtIndex(World, GPreviewState.CurrentIndex + 1);
				return;
			}

			if (Arg.IsNumeric())
			{
				ShowPreviewCowAtIndex(World, FCString::Atoi(*Arg) - 1);
				return;
			}

			const int64 EnumVal = StaticEnum<EELB_CowCategory>()->GetValueByNameString(Arg);
			if (EnumVal != INDEX_NONE && EnumVal < static_cast<int64>(EELB_CowCategory::Count))
			{
				ShowPreviewCowAtIndex(World, static_cast<int32>(EnumVal));
				return;
			}

			UE_LOG(LogTemp, Warning, TEXT("ELB.PreviewCow: 알 수 없는 인자 '%s' (Next, All, Off, Dairy~Himalaya, 번호 사용)"), *Arg);
		}));
}
#endif // !UE_BUILD_SHIPPING
