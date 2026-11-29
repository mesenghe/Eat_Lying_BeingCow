// 끼니 진행에 맞춰 원룸의 태양광·하늘광·안개를 아침, 점심, 저녁, 밤 분위기로 전환한다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ELB_RoomLightingComponent.generated.h"

// 원룸의 하루 시간대 구분.
UENUM(BlueprintType)
enum class EELB_TimeOfDay : uint8
{
	Morning,	// 아침(1·4·7끼 및 타이틀 초기 화면)
	Noon,		// 점심(2·5·8끼)
	Evening,	// 저녁 노을(3·6·9끼)
	Night		// 3일차 밤(9끼 종료 후 변신·결과)
};

// 시간대 하나에 적용할 태양광·하늘광·안개 설정값 묶음.
USTRUCT(BlueprintType)
struct FELB_LightingPreset
{
	GENERATED_BODY()

	// 방향성 태양광의 회전 각도.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FRotator SunRotation = FRotator(-38.0f, 150.0f, 0.0f);

	// 방향성 태양광의 밝기.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting", meta = (ClampMin = "0.0"))
	float SunIntensity = 6.5f;

	// 방향성 태양광의 빛깔.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor SunColor = FLinearColor(1.0f, 0.90f, 0.76f);

	// 하늘광(간접광)의 밝기.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting", meta = (ClampMin = "0.0"))
	float SkyIntensity = 1.05f;

	// 하늘광의 빛깔.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor SkyColor = FLinearColor(0.86f, 0.92f, 1.0f);

	// 원경 높이 안개의 산란 색.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor FogColor = FLinearColor(0.65f, 0.76f, 0.90f);
};

// 게임 모드에 붙어 끼니 시작(OnMealStarted)과 9끼 종료(OnRunFinished) 알림에 따라 맵 조명을 바꾼다.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class EAT_LYING_BEINGCOW_API UELB_RoomLightingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// 시간대별 기본 조명 프리셋을 채운다.
	UELB_RoomLightingComponent();

	// 현재 적용된 시간대를 돌려준다.
	UFUNCTION(BlueprintPure, Category = "Lighting")
	EELB_TimeOfDay GetCurrentTimeOfDay() const { return CurrentTimeOfDay; }

	// 끼니 번호(0~8)로부터 아침·점심·저녁을 계산해 조명을 적용한다.
	void ApplyForMealIndex(int32 MealIndex);

	// 지정한 시간대의 조명 프리셋을 월드 조명 액터에 즉시 적용한다.
	UFUNCTION(BlueprintCallable, Category = "Lighting")
	void ApplyTimeOfDay(EELB_TimeOfDay TimeOfDay);

protected:
	// 시작할 때 아침 조명을 적용하고 게임 모드 진행 이벤트에 연결한다.
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 새 끼니 시작 알림을 받아 그 끼니의 시간대 조명을 적용한다.
	void HandleMealStarted();

	// 9끼 종료 알림을 받아 밤 조명을 적용한다.
	void HandleRunFinished();

	// 시간대에 대응하는 프리셋 설정값을 돌려준다.
	const FELB_LightingPreset& GetPreset(EELB_TimeOfDay TimeOfDay) const;

	// 아침(1·4·7끼) 조명 설정값.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FELB_LightingPreset MorningPreset;

	// 점심(2·5·8끼) 조명 설정값.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FELB_LightingPreset NoonPreset;

	// 저녁(3·6·9끼) 노을 조명 설정값.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FELB_LightingPreset EveningPreset;

	// 3일차 밤 조명 설정값.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FELB_LightingPreset NightPreset;

	EELB_TimeOfDay CurrentTimeOfDay = EELB_TimeOfDay::Morning;
};
