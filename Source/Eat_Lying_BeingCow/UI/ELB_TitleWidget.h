// 타이틀 화면: 게임 이름과 시작·도감·설정 버튼. 도감은 도감 화면 task(06-4) 전까지 누를 수 없다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_TitleWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_TitleWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandleStart();

	UFUNCTION()
	void HandleCowDex();

	UFUNCTION()
	void HandleSettings();
};
