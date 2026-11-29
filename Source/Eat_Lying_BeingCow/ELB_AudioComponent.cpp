#include "ELB_AudioComponent.h"

#include "Components/AudioComponent.h"
#include "ELB_GameMode.h"
#include "ELB_SoundConfigDataAsset.h"
#include "ELB_TransformComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UELB_AudioComponent::UELB_AudioComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UELB_AudioComponent::BeginPlay()
{
	Super::BeginPlay();

	PlayedCounts.Reset();

	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnEatingStarted.AddUObject(this, &UELB_AudioComponent::HandleEatingStarted);
		GameMode->OnFoodEaten.AddUObject(this, &UELB_AudioComponent::HandleFoodEaten);
		GameMode->OnPlayerLaidDown.AddUObject(this, &UELB_AudioComponent::HandlePlayerLaidDown);
		GameMode->OnRunFinished.AddUObject(this, &UELB_AudioComponent::HandleRunFinished);

		if (UELB_TransformComponent* TransformComp = GameMode->GetTransformComponent())
		{
			TransformComp->OnTransformMoment.AddUObject(this, &UELB_AudioComponent::HandleTransformMoment);
		}
	}

	StartBackgroundMusic();
}

void UELB_AudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BgmComponent != nullptr)
	{
		BgmComponent->Stop();
		BgmComponent = nullptr;
	}

	if (AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner()))
	{
		GameMode->OnEatingStarted.RemoveAll(this);
		GameMode->OnFoodEaten.RemoveAll(this);
		GameMode->OnPlayerLaidDown.RemoveAll(this);
		GameMode->OnRunFinished.RemoveAll(this);

		if (UELB_TransformComponent* TransformComp = GameMode->GetTransformComponent())
		{
			TransformComp->OnTransformMoment.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

// 화면 버튼 클릭 시 호출되어 버튼 효과음을 재생한다.
void UELB_AudioComponent::PlayButtonClickSound()
{
	PlaySoundEvent(EELB_SoundEvent::ButtonClick);
}

// 상황별 사운드 에셋과 음량을 데이터 에셋에서 읽어 2D로 재생한다.
void UELB_AudioComponent::PlaySoundEvent(EELB_SoundEvent Event)
{
	if (Event == EELB_SoundEvent::BackgroundMusic)
	{
		StartBackgroundMusic();
		return;
	}

	const UELB_SoundConfigDataAsset* Config = GetSoundConfig();
	UWorld* World = GetWorld();
	if (Config == nullptr || World == nullptr)
	{
		return;
	}

	USoundBase* Sound = nullptr;
	float Volume = 1.0f;

	switch (Event)
	{
	case EELB_SoundEvent::Eat:
		Sound = Config->EatSound;
		Volume = Config->EatVolume;
		break;
	case EELB_SoundEvent::Chew:
		Sound = Config->ChewSound;
		Volume = Config->ChewVolume;
		break;
	case EELB_SoundEvent::LieDown:
		Sound = Config->LieDownSound;
		Volume = Config->LieDownVolume;
		break;
	case EELB_SoundEvent::Transform:
		Sound = Config->TransformSound;
		Volume = Config->TransformVolume;
		break;
	case EELB_SoundEvent::ButtonClick:
		Sound = Config->ButtonClickSound;
		Volume = Config->ButtonVolume;
		break;
	default:
		break;
	}

	if (Sound == nullptr)
	{
		return;
	}

	PlayedCounts.FindOrAdd(Event) += 1;
	UGameplayStatics::PlaySound2D(World, Sound, Volume);
	UE_LOG(LogTemp, Log, TEXT("ELB_AudioComponent: 효과음 재생 → %s (%s)"),
		*StaticEnum<EELB_SoundEvent>()->GetNameStringByValue(static_cast<int64>(Event)), *Sound->GetName());
}

// 배경음악 에셋이 지정되어 있으면 2D 루프 오디오 컴포넌트로 재생한다.
void UELB_AudioComponent::StartBackgroundMusic()
{
	const UELB_SoundConfigDataAsset* Config = GetSoundConfig();
	UWorld* World = GetWorld();
	if (Config == nullptr || Config->BackgroundMusic == nullptr || World == nullptr)
	{
		return;
	}

	if (BgmComponent != nullptr && BgmComponent->IsPlaying())
	{
		BgmComponent->SetVolumeMultiplier(Config->BgmVolume);
		return;
	}

	PlayedCounts.FindOrAdd(EELB_SoundEvent::BackgroundMusic) += 1;
	BgmComponent = UGameplayStatics::SpawnSound2D(World, Config->BackgroundMusic, Config->BgmVolume, 1.0f, 0.0f, nullptr, false, false);
	UE_LOG(LogTemp, Log, TEXT("ELB_AudioComponent: 배경음악 시작 → %s"), *Config->BackgroundMusic->GetName());
}

// 누적 재생 호출 횟수를 돌려준다.
int32 UELB_AudioComponent::GetPlayedCount(EELB_SoundEvent Event) const
{
	return PlayedCounts.FindRef(Event);
}

void UELB_AudioComponent::HandleEatingStarted()
{
	PlaySoundEvent(EELB_SoundEvent::Chew);
}

void UELB_AudioComponent::HandleFoodEaten()
{
	PlaySoundEvent(EELB_SoundEvent::Eat);
}

void UELB_AudioComponent::HandlePlayerLaidDown()
{
	PlaySoundEvent(EELB_SoundEvent::LieDown);
}

// 9끼가 끝나 밤 변신 연출에 들어가면 변신 효과음이 잘 들리도록 배경음악 음량을 살짝 낮춘다.
void UELB_AudioComponent::HandleRunFinished()
{
	const UELB_SoundConfigDataAsset* Config = GetSoundConfig();
	if (BgmComponent != nullptr && Config != nullptr)
	{
		BgmComponent->SetVolumeMultiplier(Config->BgmVolume * 0.35f);
	}
}

void UELB_AudioComponent::HandleTransformMoment()
{
	PlaySoundEvent(EELB_SoundEvent::Transform);
}

const UELB_SoundConfigDataAsset* UELB_AudioComponent::GetSoundConfig() const
{
	const AELB_GameMode* GameMode = Cast<AELB_GameMode>(GetOwner());
	return GameMode != nullptr ? GameMode->GetSoundConfig() : nullptr;
}

#if !UE_BUILD_SHIPPING
namespace
{
	// 확인용 콘솔 명령: 먹기·눕기·변신·버튼·배경음악 소리를 즉시 시험 재생한다.
	FAutoConsoleCommandWithWorldAndArgs GTestSoundCommand(
		TEXT("ELB.TestSound"),
		TEXT("확인용 사운드 시험 재생. 예: ELB.TestSound Eat | Chew | Lie | Transform | Button | Bgm"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			if (World == nullptr)
			{
				return;
			}
			const AELB_GameMode* GameMode = World->GetAuthGameMode<AELB_GameMode>();
			UELB_AudioComponent* AudioComp = GameMode != nullptr ? GameMode->GetAudioComponent() : nullptr;
			if (AudioComp == nullptr)
			{
				return;
			}

			const FString Kind = Args.IsEmpty() ? TEXT("Eat") : Args[0];
			if (Kind.Equals(TEXT("Lie"), ESearchCase::IgnoreCase) || Kind.Equals(TEXT("LieDown"), ESearchCase::IgnoreCase))
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::LieDown);
			}
			else if (Kind.Equals(TEXT("Transform"), ESearchCase::IgnoreCase) || Kind.Equals(TEXT("Moo"), ESearchCase::IgnoreCase))
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::Transform);
			}
			else if (Kind.Equals(TEXT("Chew"), ESearchCase::IgnoreCase))
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::Chew);
			}
			else if (Kind.Equals(TEXT("Button"), ESearchCase::IgnoreCase))
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::ButtonClick);
			}
			else if (Kind.Equals(TEXT("Bgm"), ESearchCase::IgnoreCase))
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::BackgroundMusic);
			}
			else
			{
				AudioComp->PlaySoundEvent(EELB_SoundEvent::Eat);
			}
		}));
}
#endif // !UE_BUILD_SHIPPING
