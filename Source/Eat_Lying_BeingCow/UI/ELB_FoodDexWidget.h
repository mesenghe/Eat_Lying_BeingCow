// 음식 도감 화면: 모든 음식의 그림, 이름, 나라와 국기를 처음부터 보여 준다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_FoodDexWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_FoodDexWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandleCowDex();

	UFUNCTION()
	void HandleBack();
};
