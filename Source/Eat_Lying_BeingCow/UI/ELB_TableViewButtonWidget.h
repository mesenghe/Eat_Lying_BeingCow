// 식탁 옆에 떠 있는 버튼. 누르면 식탁을 가까이 보고, 다시 누르면 방 전체로 돌아가게 알린다. 위치는 ELB_TableViewComponent가 정한다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ELB_TableViewButtonWidget.generated.h"

class AELB_HUD;
class UTextBlock;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_TableViewButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static UELB_TableViewButtonWidget* Create(AELB_HUD& Hud);

	// 지금 가까이 보는 중인지에 맞춰 글자를 바꾼다.
	void SetZoomed(bool bZoomed);

	// 버튼을 누르면 불린다.
	FSimpleDelegate OnToggle;

private:
	UFUNCTION()
	void HandleClicked();

	TWeakObjectPtr<AELB_HUD> OwnerHud;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;
};
