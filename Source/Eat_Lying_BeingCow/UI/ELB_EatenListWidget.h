// 플레이 중 오른쪽 위에 두는 먹은 음식 목록. 제목 버튼이나 키로 펼치고 접는다. 나라별 합계는 보여 주지 않는다(GDD 6번).

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_EatenListWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_EatenListWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

public:
	// 목록을 펼치거나 접는다.
	void ToggleList();

protected:
	virtual void BuildContent(UVerticalBox& Content) override;
	virtual bool IsCornerOverlay() const override { return true; }
	virtual bool IsOverlayOnRight() const override { return true; }
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void HandleToggle();

	// 지금까지의 기록으로 목록을 다시 만든다.
	void RebuildList();

	// 목록 안의 글자 하나를 만든다.
	UTextBlock* MakeText(const FText& Text, int32 Size, const FLinearColor& Color);

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ListBox;

	bool bOpen = false;
	int32 ShownVersion = INDEX_NONE;
};
