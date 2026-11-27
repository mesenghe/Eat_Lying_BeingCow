// 결과 카드: 9끼 판정 뒤 결과 이름, 소 순도, 목표 달성 여부, 한 줄 코멘트를 보여 주고 다시 하기 버튼을 둔다.

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameMode.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_ResultCardWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_ResultCardWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

public:
	// 화면을 만들기 전에 보여 줄 결과를 넘긴다.
	void SetSummary(const FELB_ResultSummary& InSummary) { Summary = InSummary; }

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandlePlayAgain();

	FELB_ResultSummary Summary;
};
