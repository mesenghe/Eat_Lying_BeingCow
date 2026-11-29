// 게임 모드의 사운드 데이터 에셋을 읽어 배경음악을 켜고 먹기·눕기·변신·UI 버튼 클릭 효과음을 재생한다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ELB_AudioComponent.generated.h"

class UAudioComponent;
class UELB_SoundConfigDataAsset;

// 사운드 재생 상황 종류.
UENUM(BlueprintType)
enum class EELB_SoundEvent : uint8
{
	Eat,
	LieDown,
	Transform,
	ButtonClick,
	BackgroundMusic,
	Chew
};

// 게임 모드에 부착되어 게임 이벤트와 UI 버튼 클릭에 맞춰 소리를 낸다.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class EAT_LYING_BEINGCOW_API UELB_AudioComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Tick 없이 이벤트 기반으로 동작하도록 초기화한다.
	UELB_AudioComponent();

	// UI 버튼을 클릭했을 때 버튼 효과음을 재생한다.
	void PlayButtonClickSound();

	// 지정한 사운드 이벤트를 재생한다.
	UFUNCTION(BlueprintCallable, Category = "Sound")
	void PlaySoundEvent(EELB_SoundEvent Event);

	// 배경음악을 시작한다(이미 재생 중이면 다시 켜지 않는다).
	void StartBackgroundMusic();

	// 이번 실행에서 해당 사운드 이벤트가 재생 호출된 횟수를 돌려준다(검증용).
	int32 GetPlayedCount(EELB_SoundEvent Event) const;

protected:
	// 게임 모드·변신 컴포넌트의 이벤트에 연결하고 배경음악을 시작한다.
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleEatingStarted();
	void HandleFoodEaten();
	void HandlePlayerLaidDown();
	void HandleRunFinished();
	void HandleTransformMoment();

	const UELB_SoundConfigDataAsset* GetSoundConfig() const;

	// 현재 재생 중인 배경음악 오디오 컴포넌트.
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BgmComponent;

	// 이벤트별 재생 호출 횟수.
	TMap<EELB_SoundEvent, int32> PlayedCounts;
};
