#include "ELB_RoomLightingComponent.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "ELB_GameMode.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

// 아침(따뜻한 동쪽 햇살), 점심(밝은 정오 햇살), 저녁(붉은 노을), 밤(푸른 달빛) 기본값을 설정한다.
UELB_RoomLightingComponent::UELB_RoomLightingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	MorningPreset.SunRotation = FRotator(-36.0f, 148.0f, 0.0f);
	MorningPreset.SunIntensity = 6.2f;
	MorningPreset.SunColor = FLinearColor(1.0f, 0.88f, 0.70f);
	MorningPreset.SkyIntensity = 1.05f;
	MorningPreset.SkyColor = FLinearColor(0.84f, 0.91f, 1.0f);
	MorningPreset.FogColor = FLinearColor(0.66f, 0.76f, 0.90f);

	NoonPreset.SunRotation = FRotator(-68.0f, 175.0f, 0.0f);
	NoonPreset.SunIntensity = 9.5f;
	NoonPreset.SunColor = FLinearColor(1.0f, 0.98f, 0.94f);
	NoonPreset.SkyIntensity = 1.35f;
	NoonPreset.SkyColor = FLinearColor(0.94f, 0.97f, 1.0f);
	NoonPreset.FogColor = FLinearColor(0.58f, 0.76f, 0.96f);

	EveningPreset.SunRotation = FRotator(-26.0f, -142.0f, 0.0f);
	EveningPreset.SunIntensity = 4.6f;
	EveningPreset.SunColor = FLinearColor(1.0f, 0.48f, 0.22f);
	EveningPreset.SkyIntensity = 0.82f;
	EveningPreset.SkyColor = FLinearColor(0.76f, 0.52f, 0.64f);
	EveningPreset.FogColor = FLinearColor(0.46f, 0.28f, 0.34f);

	NightPreset.SunRotation = FRotator(-44.0f, 160.0f, 0.0f);
	NightPreset.SunIntensity = 0.25f;
	NightPreset.SunColor = FLinearColor(0.30f, 0.42f, 0.78f);
	NightPreset.SkyIntensity = 0.18f;
	NightPreset.SkyColor = FLinearColor(0.16f, 0.24f, 0.48f);
	NightPreset.FogColor = FLinearColor(0.03f, 0.05f, 0.12f);
}

void UELB_RoomLightingComponent::BeginPlay()
{
	Super::BeginPlay();

	ApplyTimeOfDay(EELB_TimeOfDay::Morning);

	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnMealStarted.AddUObject(this, &UELB_RoomLightingComponent::HandleMealStarted);
		GameMode->OnRunFinished.AddUObject(this, &UELB_RoomLightingComponent::HandleRunFinished);
	}
}

void UELB_RoomLightingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnMealStarted.RemoveAll(this);
		GameMode->OnRunFinished.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

// 끼니 순서를 하루 3끼(0=아침, 1=점심, 2=저녁)로 나눈 나머지로 시간대를 고른다.
void UELB_RoomLightingComponent::ApplyForMealIndex(int32 MealIndex)
{
	const int32 MealOfDay = FMath::Max(0, MealIndex) % 3;
	switch (MealOfDay)
	{
	case 0:
		ApplyTimeOfDay(EELB_TimeOfDay::Morning);
		break;
	case 1:
		ApplyTimeOfDay(EELB_TimeOfDay::Noon);
		break;
	default:
		ApplyTimeOfDay(EELB_TimeOfDay::Evening);
		break;
	}
}

// 월드의 방향성 광원, 하늘광, 안개 컴포넌트에 시간대 프리셋을 반영한다.
void UELB_RoomLightingComponent::ApplyTimeOfDay(EELB_TimeOfDay TimeOfDay)
{
	CurrentTimeOfDay = TimeOfDay;

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const FELB_LightingPreset& Preset = GetPreset(TimeOfDay);

	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (ULightComponent* LightComp = It->GetLightComponent())
		{
			LightComp->SetMobility(EComponentMobility::Movable);
			It->SetActorRotation(Preset.SunRotation);
			LightComp->SetIntensity(Preset.SunIntensity);
			LightComp->SetLightColor(Preset.SunColor);
		}
	}

	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (USkyLightComponent* SkyComp = It->GetLightComponent())
		{
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->SetIntensity(Preset.SkyIntensity);
			SkyComp->SetLightColor(Preset.SkyColor);
			SkyComp->RecaptureSky();
		}
	}

	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (UExponentialHeightFogComponent* FogComp = It->GetComponent())
		{
			FogComp->SetFogInscatteringColor(Preset.FogColor);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("ELB_RoomLightingComponent: 시간대 조명 변경 → %s"),
		*StaticEnum<EELB_TimeOfDay>()->GetNameStringByValue(static_cast<int64>(TimeOfDay)));
}

void UELB_RoomLightingComponent::HandleMealStarted()
{
	if (const AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		ApplyForMealIndex(GameMode->GetMealIndex());
	}
}

void UELB_RoomLightingComponent::HandleRunFinished()
{
	ApplyTimeOfDay(EELB_TimeOfDay::Night);
}

const FELB_LightingPreset& UELB_RoomLightingComponent::GetPreset(EELB_TimeOfDay TimeOfDay) const
{
	switch (TimeOfDay)
	{
	case EELB_TimeOfDay::Morning:
		return MorningPreset;
	case EELB_TimeOfDay::Noon:
		return NoonPreset;
	case EELB_TimeOfDay::Evening:
		return EveningPreset;
	case EELB_TimeOfDay::Night:
	default:
		return NightPreset;
	}
}

#if !UE_BUILD_SHIPPING
namespace
{
	// 확인용 콘솔 명령: 끼니를 넘기지 않고 아침·점심·저녁·밤 조명을 즉시 바꿔 본다.
	FAutoConsoleCommandWithWorldAndArgs GPreviewTimeCommand(
		TEXT("ELB.PreviewTime"),
		TEXT("확인용 시간대 조명 전환. 예: ELB.PreviewTime Morning | Noon | Evening | Night"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			if (World == nullptr)
			{
				return;
			}
			const AELB_GameMode* GameMode = World->GetAuthGameMode<AELB_GameMode>();
			UELB_RoomLightingComponent* LightingComp = GameMode != nullptr ? GameMode->GetRoomLightingComponent() : nullptr;
			if (LightingComp == nullptr)
			{
				return;
			}

			const FString Name = Args.IsEmpty() ? TEXT("Morning") : Args[0];
			if (Name.Equals(TEXT("Noon"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Lunch"), ESearchCase::IgnoreCase))
			{
				LightingComp->ApplyTimeOfDay(EELB_TimeOfDay::Noon);
			}
			else if (Name.Equals(TEXT("Evening"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("Sunset"), ESearchCase::IgnoreCase))
			{
				LightingComp->ApplyTimeOfDay(EELB_TimeOfDay::Evening);
			}
			else if (Name.Equals(TEXT("Night"), ESearchCase::IgnoreCase))
			{
				LightingComp->ApplyTimeOfDay(EELB_TimeOfDay::Night);
			}
			else
			{
				LightingComp->ApplyTimeOfDay(EELB_TimeOfDay::Morning);
			}
		}));
}
#endif // !UE_BUILD_SHIPPING
