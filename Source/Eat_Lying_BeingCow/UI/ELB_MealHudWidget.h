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

	// 매 프레임 게임 모드의 끼니 상태를 읽어 글자와 게이지를 바꾼다.
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 음식 메시가 생기기 전까지 자리를 구분하는 모양 이름(Sphere 등)을 지금 언어로 바꾼다. 문구가 없으면 그대로 쓴다.
	static FText GetShapeText(const FString& ShapeName);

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
};
