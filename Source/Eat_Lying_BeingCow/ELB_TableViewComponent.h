// 플레이어 컨트롤러에 붙어 식탁 가까이 보기(카메라 전환, 식탁 옆 버튼)와 음식에 마우스를 올렸을 때의 정보 상자를 맡는다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ELB_TableViewComponent.generated.h"

class ACameraActor;
class AELB_DiningTable;
class AELB_GameMode;
class APlayerController;
class UELB_FoodInfoWidget;
class UELB_TableViewButtonWidget;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_TableViewComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UELB_TableViewComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 식탁 가까이 보기와 방 전체 보기를 바꾼다. 식탁 단계가 아니면 무시한다.
	void ToggleZoom();

	bool IsZoomed() const { return bZoomed; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 카메라를 옮기고, 다 옮긴 뒤 이름표를 새 시점에 맞춘다.
	void SetZoomed(bool bNewZoomed);

	// 식탁 옆 버튼을 화면에 보이는 식탁 오른쪽 아래에 둔다.
	void UpdateButton(const AELB_DiningTable& Table);

	// 커서 아래 음식의 정보 상자를 보이거나 감춘다.
	void UpdateFoodInfo(const AELB_GameMode& GameMode, const AELB_DiningTable& Table);

	// 식탁 단계가 아닐 때 버튼과 정보 상자를 감추고 방 전체로 돌아간다.
	void HideAll();

	APlayerController* GetPlayerController() const;

	// 가까이 볼 때 식탁 윗면 가운데에서 카메라까지의 거리(cm).
	UPROPERTY(EditDefaultsOnly, Category = "Table View", meta = (ClampMin = "80.0"))
	float ZoomDistance = 205.0f;

	// 시점을 바꾸는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Table View", meta = (ClampMin = "0.0"))
	float BlendSeconds = 0.35f;

	UPROPERTY(Transient)
	TObjectPtr<UELB_TableViewButtonWidget> ButtonWidget;

	UPROPERTY(Transient)
	TObjectPtr<UELB_FoodInfoWidget> InfoWidget;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> ZoomCamera;

	// 가까이 보기 전의 시점.
	TWeakObjectPtr<AActor> RoomViewTarget;

	FTimerHandle LabelTimer;
	bool bZoomed = false;
};
