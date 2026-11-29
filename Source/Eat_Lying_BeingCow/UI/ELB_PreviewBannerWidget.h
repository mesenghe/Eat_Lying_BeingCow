// 확인용 미리보기(ELB.PreviewCow 등)에서 화면 왼쪽 위에 한 줄 안내 문구를 띄우는 위젯.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_PreviewBannerWidget.generated.h"

class UTextBlock;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_PreviewBannerWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

public:
	// 표시할 안내 문구를 바꾼다.
	void SetBannerText(const FText& InText);

protected:
	// 왼쪽 위 구석 배너의 텍스트 블록을 만든다.
	virtual void BuildContent(UVerticalBox& Content) override;
	virtual bool IsCornerOverlay() const override { return true; }

private:
	FText PendingText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BannerTextBlock;
};
