// 플레이어 Blueprint에 배치한 소 부위 메시를 소력 단계에 맞춰 표시한다.
#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "ELB_GameTypes.h"
#include "ELB_CowPartMeshComponent.generated.h"

UCLASS(ClassGroup = (ELB), meta = (BlueprintSpawnableComponent))
class EAT_LYING_BEINGCOW_API UELB_CowPartMeshComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	// 부위는 시각 효과이며 가구 클릭이나 길찾기에 영향을 주지 않는다.
	UELB_CowPartMeshComponent();

	// 이 컴포넌트가 담당하는 소 부위를 돌려준다.
	EELB_CowPart GetPart() const { return Part; }

protected:
	// 이미 자란 단계까지 반영하고 이후 성장 알림을 받는다.
	virtual void BeginPlay() override;

	// 성장 알림을 해제한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Cow Parts")
	EELB_CowPart Part = EELB_CowPart::Ears;

	// 이번에 돋아난 부위에 해당하는 메시를 보인다.
	UFUNCTION()
	void HandleCowPartGrown(EELB_CowPart GrownPart, int32 Stage);
};
