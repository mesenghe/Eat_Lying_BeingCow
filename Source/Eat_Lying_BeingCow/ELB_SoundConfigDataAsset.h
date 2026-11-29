// 먹기·눕기·변신·버튼 클릭 효과음과 배경음악에 사용할 사운드 에셋과 기본 음량을 에디터에서 지정하는 데이터 에셋.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ELB_SoundConfigDataAsset.generated.h"

class USoundBase;

UCLASS(BlueprintType)
class EAT_LYING_BEINGCOW_API UELB_SoundConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// 사운드 설정 기본 음량을 초기화한다.
	UELB_SoundConfigDataAsset();

	// 음식을 하나 다 먹었을 때 재생하는 효과음.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> EatSound;

	// 음식을 먹는 동안 재생하는 씹는 소리.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> ChewSound;

	// 침대·소파에 실제로 누울 때 재생하는 효과음.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> LieDownSound;

	// 3일차 밤 변신 순간에 재생하는 "음매" 효과음.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> TransformSound;

	// 화면의 버튼을 클릭할 때 재생하는 효과음.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> ButtonClickSound;

	// 플레이 내내 반복 재생하는 원룸 배경음악.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sound")
	TObjectPtr<USoundBase> BackgroundMusic;

	// 먹는 소리 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float EatVolume = 0.85f;

	// 씹는 소리 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float ChewVolume = 0.9f;

	// 눕는 소리 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float LieDownVolume = 0.85f;

	// 변신 소리 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float TransformVolume = 1.0f;

	// 버튼 클릭 소리 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float ButtonVolume = 0.75f;

	// 배경음악 음량 배율.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BgmVolume = 0.45f;
};
