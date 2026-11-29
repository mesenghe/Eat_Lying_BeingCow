// 플레이 중 왼쪽 위 HUD: 일차·끼니, 단계 안내와 남은 시간, 식후 눕기 배율 게이지, 식탁 음식 4개, 돋아난 소 부위. 클릭은 뒤쪽 게임으로 지나간다.
// 음식 계열 태그, 계열 점수, 소력 숫자, 1위 계열, 예상 결과는 보여 주지 않는다(GDD 6번 진행 피드백 규칙).

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_MealHudWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_MealHudWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;
	virtual bool IsCornerOverlay() const override { return true; }
	// 가장 긴 안내 문구(영어 눕기 안내)가 한 줄에 들어가는 너비.
	virtual float GetOverlayWidth() const override { return 576.0f; }

	// 매 프레임 게임 모드의 끼니 상태를 읽어 글자와 게이지를 바꾼다.
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MealText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Gauge;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> FoodTexts;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PartsText;

	// 음식에 마우스를 올려 보라는 안내. 음식을 고르는 동안만 보인다.
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HoverHintText;
};
