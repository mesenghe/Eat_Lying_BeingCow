#include "ELB_TransformComponent.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "ELB_DisplayCow.h"
#include "ELB_GameMode.h"
#include "ELB_PlayerCharacter.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Sound/SoundBase.h"
#include "UI/ELB_HUD.h"

UELB_TransformComponent::UELB_TransformComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UELB_TransformComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnRunFinished.AddUObject(this, &UELB_TransformComponent::HandleRunFinished);
	}
}

void UELB_TransformComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnRunFinished.RemoveAll(this);
	}
	CleanupStageActors();
	Super::EndPlay(EndPlayReason);
}

void UELB_TransformComponent::HandleRunFinished()
{
	if (const AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		PlaySequence(GameMode->GetFinalJudgeResult());
	}
}

void UELB_TransformComponent::PlaySequence(const FELB_JudgeResult& InResult)
{
	CleanupStageActors();

	ActiveResult = InResult;
	Step = EStep::NightLeadIn;
	StepElapsed = 0.0f;
	PopTargetComponent = nullptr;
	PopFinalScale = FVector::OneVector;

	SetupNightStage();
	SetComponentTickEnabled(true);

	UE_LOG(LogTemp, Log, TEXT("ELB_TransformComponent: 3일차 밤 변신 연출 시작 (결과=%d, 1위 계열=%s)"),
		static_cast<int32>(ActiveResult.Outcome),
		*StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(ActiveResult.TopCategory)));
}

void UELB_TransformComponent::SetupNightStage()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// 원룸의 기본 조명 액터들을 밤 달빛 분위기로 전환한다.
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (ULightComponent* LightComp = It->GetLightComponent())
		{
			LightComp->SetMobility(EComponentMobility::Movable);
			LightComp->SetIntensity(NightDirectionalIntensity);
			LightComp->SetLightColor(NightDirectionalColor);
		}
	}

	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (USkyLightComponent* SkyComp = It->GetLightComponent())
		{
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->SetIntensity(NightSkyIntensity);
			SkyComp->SetLightColor(NightSkyColor);
			SkyComp->RecaptureSky();
		}
	}

	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (UExponentialHeightFogComponent* FogComp = It->GetComponent())
		{
			FogComp->SetFogInscatteringColor(FLinearColor(0.03f, 0.05f, 0.12f));
		}
	}

	const FVector CameraLocation(-295.0f, -345.0f, 152.0f);
	const FVector LookTarget = StageFloorLocation + FVector(0.0f, 0.0f, 82.0f);
	StageFacingYaw = (CameraLocation - StageFloorLocation).Rotation().Yaw;

	// 침대·소파에 누워 있었더라도 방 가운데 무대 자리로 세워 카메라를 바라보게 한다.
	for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
	{
		It->SetActorHiddenInGame(false);
		It->PrepareForEnding(StageFloorLocation, StageFacingYaw);
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	StageLight = World->SpawnActor<APointLight>(StageFloorLocation + FVector(-95.0f, -95.0f, 205.0f), FRotator::ZeroRotator, SpawnParams);
	if (StageLight != nullptr && StageLight->PointLightComponent != nullptr)
	{
		StageLight->PointLightComponent->SetMobility(EComponentMobility::Movable);
		StageLight->PointLightComponent->SetIntensity(StageLightIntensity * 0.65f);
		StageLight->PointLightComponent->SetLightColor(StageLightColor);
		StageLight->PointLightComponent->SetAttenuationRadius(680.0f);
	}

	// 결과 카드가 화면 왼쪽에 뜨므로 카메라를 왼쪽으로 돌려 변신 대상이 화면 오른쪽에 서게 한다.
	constexpr float ResultCardYawOffset = -10.0f;
	FRotator CameraRotation = UKismetMathLibrary::FindLookAtRotation(CameraLocation, LookTarget);
	CameraRotation.Yaw += ResultCardYawOffset;
	StageCamera = World->SpawnActor<ACameraActor>(CameraLocation, CameraRotation, SpawnParams);
	if (StageCamera != nullptr && StageCamera->GetCameraComponent() != nullptr)
	{
		StageCamera->GetCameraComponent()->SetFieldOfView(56.0f);
		StageCamera->GetCameraComponent()->bConstrainAspectRatio = false;

		// 자동 노출은 어두운 밤 장면을 몇 초에 걸쳐 밝게 끌어올려 얼굴과 금색이 하얗게 뜬다. 이 카메라에서만 노출을 고정한다.
		FPostProcessSettings& PostProcess = StageCamera->GetCameraComponent()->PostProcessSettings;
		PostProcess.bOverride_AutoExposureMethod = true;
		PostProcess.AutoExposureMethod = AEM_Manual;
		PostProcess.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		PostProcess.AutoExposureApplyPhysicalCameraExposure = false;
		PostProcess.bOverride_AutoExposureBias = true;
		PostProcess.AutoExposureBias = NightExposureBias;
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetViewTargetWithBlend(StageCamera, 0.55f, VTBlend_Cubic);
		}
	}
}

void UELB_TransformComponent::TriggerTransformation()
{
	UWorld* World = GetWorld();
	const AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner());
	if (World == nullptr)
	{
		return;
	}

	// 변신 순간 효과음 자리와 알림(실제 사운드 에셋 연결은 09-3).
	if (TransformSound != nullptr)
	{
		UGameplayStatics::PlaySound2D(World, TransformSound);
	}
	OnTransformMoment.Broadcast();

	if (StageLight != nullptr && StageLight->PointLightComponent != nullptr)
	{
		StageLight->PointLightComponent->SetIntensity(StageLightIntensity * 1.6f);
	}

	AELB_PlayerCharacter* PlayerChar = nullptr;
	for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
	{
		PlayerChar = *It;
		break;
	}

	const bool bTurnIntoCow = ActiveResult.Outcome == EELB_JudgeOutcome::Cow
		|| ActiveResult.Outcome == EELB_JudgeOutcome::Hybrid
		|| ActiveResult.Outcome == EELB_JudgeOutcome::Golden;

	if (bTurnIntoCow)
	{
		if (PlayerChar != nullptr)
		{
			PlayerChar->SetActorHiddenInGame(true);
		}

		TSubclassOf<AELB_DisplayCow> CowClass = GameMode != nullptr ? GameMode->GetDisplayCowClass() : nullptr;
		if (CowClass != nullptr)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			// 잡종소는 좌우 반반이 한눈에 보이도록 카메라에 좀 더 정면으로 세우고, 일반·황금소는 3/4 각도로 세운다.
			const float YawOffset = ActiveResult.Outcome == EELB_JudgeOutcome::Hybrid ? -10.0f : -28.0f;
			SpawnedCow = World->SpawnActor<AELB_DisplayCow>(CowClass, StageFloorLocation, FRotator(0.0f, StageFacingYaw + YawOffset, 0.0f), SpawnParams);
			if (SpawnedCow != nullptr)
			{
				if (ActiveResult.Outcome == EELB_JudgeOutcome::Golden)
				{
					SpawnedCow->SetGoldenCategory(ActiveResult.TopCategory);
					if (StageLight != nullptr && StageLight->PointLightComponent != nullptr)
					{
						StageLight->PointLightComponent->SetLightColor(FLinearColor(1.0f, 0.88f, 0.55f));
					}
				}
				else if (ActiveResult.Outcome == EELB_JudgeOutcome::Hybrid)
				{
					SpawnedCow->SetHybridCategories(ActiveResult.TopCategory, ActiveResult.SecondCategory);
				}
				else
				{
					SpawnedCow->SetCowCategory(ActiveResult.TopCategory);
				}
				PopTargetComponent = SpawnedCow->GetRootComponent();
				PopFinalScale = FVector::OneVector;
				PopTargetComponent->SetRelativeScale3D(PopFinalScale * 0.35f);
			}
		}
		UE_LOG(LogTemp, Log, TEXT("ELB_TransformComponent: 소 외형으로 변신 완료 (결과=%d, 1위=%s, 2위=%s)"),
			static_cast<int32>(ActiveResult.Outcome),
			*StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(ActiveResult.TopCategory)),
			*StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(ActiveResult.SecondCategory)));
	}
	else if (ActiveResult.Outcome == EELB_JudgeOutcome::HalfCow)
	{
		// 반인반소는 사람 몸에 돋아난 중립 소 부위를 그대로 유지한다.
		if (PlayerChar != nullptr)
		{
			PlayerChar->SetActorHiddenInGame(false);
			PopTargetComponent = PlayerChar->GetBodyRootComponent();
			if (PopTargetComponent != nullptr)
			{
				PopFinalScale = FVector::OneVector;
				PopTargetComponent->SetRelativeScale3D(PopFinalScale * 0.8f);
			}
		}
		UE_LOG(LogTemp, Log, TEXT("ELB_TransformComponent: 반인반소 유지(중립 소 부위 유지)"));
	}
	else
	{
		// 사람 그대로는 돋아났던 임시 소 부위까지 숨겨 온전한 사람 모습으로 마친다.
		if (PlayerChar != nullptr)
		{
			PlayerChar->SetActorHiddenInGame(false);
			PlayerChar->HideNeutralCowParts();
		}
		UE_LOG(LogTemp, Log, TEXT("ELB_TransformComponent: 사람 그대로 유지"));
	}
}

void UELB_TransformComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	StepElapsed += DeltaTime;

	if (Step == EStep::NightLeadIn)
	{
		// 변신 직전 몸이 살짝 떨리는 긴장 연출.
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
			{
				if (USceneComponent* BodyRoot = It->GetBodyRootComponent())
				{
					const float Shake = FMath::Sin(StepElapsed * 55.0f) * 2.2f;
					BodyRoot->SetRelativeLocation(FVector(0.0f, Shake, 0.0f));
				}
			}
		}

		if (StepElapsed >= NightLeadInSeconds)
		{
			if (UWorld* World = GetWorld())
			{
				for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
				{
					if (USceneComponent* BodyRoot = It->GetBodyRootComponent())
					{
						BodyRoot->SetRelativeLocation(FVector::ZeroVector);
					}
				}
			}
			Step = EStep::RevealHold;
			StepElapsed = 0.0f;
			TriggerTransformation();
		}
		return;
	}

	if (Step == EStep::RevealHold)
	{
		if (PopTargetComponent != nullptr)
		{
			const float Alpha = FMath::Clamp(StepElapsed / FMath::Max(0.05f, PopDurationSeconds), 0.0f, 1.0f);
			const float Overshoot = Alpha < 0.7f
				? FMath::Lerp(0.35f, 1.12f, Alpha / 0.7f)
				: FMath::Lerp(1.12f, 1.0f, (Alpha - 0.7f) / 0.3f);
			PopTargetComponent->SetRelativeScale3D(PopFinalScale * Overshoot);
		}

		if (StageLight != nullptr && StageLight->PointLightComponent != nullptr)
		{
			const float LightAlpha = FMath::Clamp(StepElapsed / 0.45f, 0.0f, 1.0f);
			StageLight->PointLightComponent->SetIntensity(FMath::Lerp(StageLightIntensity * 1.6f, StageLightIntensity, LightAlpha));
		}

		if (StepElapsed >= PostTransformHoldSeconds)
		{
			if (PopTargetComponent != nullptr)
			{
				PopTargetComponent->SetRelativeScale3D(PopFinalScale);
			}
			Step = EStep::Done;
			SetComponentTickEnabled(false);
			UE_LOG(LogTemp, Log, TEXT("ELB_TransformComponent: 변신 연출 종료 → 결과 카드 표시"));
			OnSequenceFinished.Broadcast();
		}
	}
}

void UELB_TransformComponent::RotateResult(float DeltaYaw)
{
	if (Step != EStep::Done || GetWorld() == nullptr)
	{
		return;
	}

	const FRotator Delta(0.0f, DeltaYaw, 0.0f);
	if (SpawnedCow != nullptr)
	{
		SpawnedCow->AddActorWorldRotation(Delta);
		SpawnedCow->RefreshHybridSplit();
		return;
	}
	for (TActorIterator<AELB_PlayerCharacter> It(GetWorld()); It; ++It)
	{
		It->SetActorRotation(It->GetActorRotation() + Delta);
	}
}

void UELB_TransformComponent::CleanupStageActors()
{
	if (SpawnedCow != nullptr)
	{
		SpawnedCow->Destroy();
		SpawnedCow = nullptr;
	}
	if (StageLight != nullptr)
	{
		StageLight->Destroy();
		StageLight = nullptr;
	}
	if (StageCamera != nullptr)
	{
		StageCamera->Destroy();
		StageCamera = nullptr;
	}
	PopTargetComponent = nullptr;
}

#if !UE_BUILD_SHIPPING
namespace
{
	// 확인용 콘솔 명령: 9끼를 기다리지 않고 지정한 판정 결과(Human, HalfCow, Dairy~Italy)로 3일차 밤 변신 연출과 결과 카드를 바로 실행한다.
	FAutoConsoleCommandWithWorldAndArgs GTestTransformCommand(
		TEXT("ELB.TestTransform"),
		TEXT("확인용 3일차 밤 변신 연출 실행. 예: ELB.TestTransform Korea | Hybrid Dairy UK | Golden Highland | HalfCow | Human"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			if (World == nullptr)
			{
				return;
			}

			AELB_GameMode* GameMode = World->GetAuthGameMode<AELB_GameMode>();
			UELB_TransformComponent* TransformComp = GameMode != nullptr ? GameMode->GetTransformComponent() : nullptr;
			APlayerController* PC = World->GetFirstPlayerController();
			AELB_HUD* Hud = PC != nullptr ? PC->GetHUD<AELB_HUD>() : nullptr;
			if (GameMode == nullptr || TransformComp == nullptr)
			{
				return;
			}

			auto ParseCategoryOr = [](const FString& Name, EELB_CowCategory Fallback)
			{
				const int64 Val = StaticEnum<EELB_CowCategory>()->GetValueByNameString(Name);
				return (Val != INDEX_NONE && Val < static_cast<int64>(EELB_CowCategory::Count))
					? static_cast<EELB_CowCategory>(Val)
					: Fallback;
			};

			const FString Mode = Args.IsEmpty() ? TEXT("Korea") : Args[0];
			FELB_JudgeResult FakeResult;
			FakeResult.TopCategory = EELB_CowCategory::Korea;
			FakeResult.SecondCategory = EELB_CowCategory::Dairy;

			if (Mode.Equals(TEXT("Human"), ESearchCase::IgnoreCase))
			{
				FakeResult.Outcome = EELB_JudgeOutcome::Human;
				FakeResult.CowPower = 54.0f;
				FakeResult.PurityPercent = 0.0f;
			}
			else if (Mode.Equals(TEXT("HalfCow"), ESearchCase::IgnoreCase))
			{
				FakeResult.Outcome = EELB_JudgeOutcome::HalfCow;
				FakeResult.CowPower = 150.0f;
				FakeResult.PurityPercent = 65.0f;
				for (TActorIterator<AELB_PlayerCharacter> It(World); It; ++It)
				{
					It->ShowNeutralCowPartsUpTo(3);
				}
			}
			else if (Mode.Equals(TEXT("Hybrid"), ESearchCase::IgnoreCase))
			{
				FakeResult.Outcome = EELB_JudgeOutcome::Hybrid;
				FakeResult.TopCategory = Args.Num() >= 2 ? ParseCategoryOr(Args[1], EELB_CowCategory::Dairy) : EELB_CowCategory::Dairy;
				FakeResult.SecondCategory = Args.Num() >= 3 ? ParseCategoryOr(Args[2], EELB_CowCategory::UK) : EELB_CowCategory::UK;
				if (FakeResult.SecondCategory == FakeResult.TopCategory)
				{
					FakeResult.SecondCategory = FakeResult.TopCategory == EELB_CowCategory::Korea ? EELB_CowCategory::China : EELB_CowCategory::Korea;
				}
				FakeResult.CowPower = 240.0f;
				FakeResult.PurityPercent = 52.0f;
			}
			else if (Mode.Equals(TEXT("Golden"), ESearchCase::IgnoreCase))
			{
				FakeResult.Outcome = EELB_JudgeOutcome::Golden;
				FakeResult.TopCategory = Args.Num() >= 2 ? ParseCategoryOr(Args[1], EELB_CowCategory::Korea) : EELB_CowCategory::Korea;
				FakeResult.CowPower = 320.0f;
				FakeResult.PurityPercent = 78.0f;
			}
			else
			{
				FakeResult.Outcome = EELB_JudgeOutcome::Cow;
				FakeResult.CowPower = 260.0f;
				FakeResult.PurityPercent = 72.0f;
				FakeResult.TopCategory = ParseCategoryOr(Mode, EELB_CowCategory::Korea);
			}

			if (Hud != nullptr)
			{
				Hud->ClearScreen();
				TransformComp->OnSequenceFinished.RemoveAll(Hud);
				TransformComp->OnSequenceFinished.AddUObject(Hud, &AELB_HUD::ShowResult);
			}

			GameMode->ApplyJudgeResultForTest(FakeResult);
			TransformComp->PlaySequence(FakeResult);
		}));
}
#endif // !UE_BUILD_SHIPPING
