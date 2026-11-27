// 운세 화면: 입력한 생년월일로 계산한 별자리, 띠, 오늘의 운세(행운 계열)를 보여 주고 목표 소 선택으로 넘어간다. 나이와 나이 계수는 보여 주지 않는다(GDD 7번).

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameTypes.h"
#include "../ELB_ProfileCalc.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_FortuneWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_FortuneWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

public:
	// 화면을 만들기 전에 보여 줄 프로필과 계산 결과를 넘긴다.
	void SetFortune(const FELB_PlayerProfile& InProfile, const FELB_ProfileResult& InResult);

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandleNext();

	UFUNCTION()
	void HandleBack();

	FELB_PlayerProfile Profile;
	FELB_ProfileResult Result;
};
