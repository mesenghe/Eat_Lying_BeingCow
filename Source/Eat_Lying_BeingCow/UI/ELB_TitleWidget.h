// 타이틀 화면: 게임 이름과 시작·도감·설정·종료 버튼.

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

	UFUNCTION()
	void HandleQuit();
};
