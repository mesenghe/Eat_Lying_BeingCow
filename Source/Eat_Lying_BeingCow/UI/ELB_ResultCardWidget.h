// 결과 카드: 9끼 판정 뒤 결과 이름, 소 순도, 도감 기록 변화(새 발견, 최고 순도), 한 줄 코멘트를 보여 주고 다시 하기 버튼을 둔다.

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

	// 화면 오른쪽에 선 변신 결과를 가리지 않도록 카드를 왼쪽에 둔다. 카메라 구도는 ELB_TransformComponent가 맞춘다.
	virtual EHorizontalAlignment GetMenuCardAlignment() const override { return HAlign_Left; }

	// 변신 결과의 색이 잘 보이도록 다른 메뉴보다 옅게 덮는다.
	virtual FLinearColor GetBackdropColor() const override { return ELB_UITheme::GetBackdropDimColor().CopyWithNewOpacity(0.12f); }

private:
	UFUNCTION()
	void HandlePlayAgain();

	// 새 발견, 최고 순도 갱신, 지금까지의 최고 순도 중 하나를 붙인다. 순도가 없는 이미 만난 결과면 붙이지 않는다.
	void AddRecordLine(UVerticalBox& InfoCard);

	FELB_ResultSummary Summary;
};
