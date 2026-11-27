// 도감 화면: 1차 소 8종과 특수 결과 4종의 발견 여부와 최고 순도. 아직 못 만난 결과는 이름 대신 ??? 로 가린다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_CowDexWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_CowDexWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandleBack();
};
