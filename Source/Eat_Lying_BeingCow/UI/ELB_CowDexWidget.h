// 소 도감 화면: 소 13종과 특수 결과 4종의 발견 여부. 아직 못 만난 결과는 이름 대신 ???로 가리고, 누르면 힌트를 보여 준다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_CowDexWidget.generated.h"

class UBorder;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_CowDexWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

	// 못 만난 칸을 누르면 ???와 힌트를 번갈아 보여 준다.
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UFUNCTION()
	void HandleFoodDex();

	UFUNCTION()
	void HandleBack();

	// 못 만난 칸마다 카드, 글자, 저장 키. 같은 인덱스가 같은 칸이다.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> LockedCards;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> LockedTexts;

	TArray<FName> LockedKeys;
	TSet<int32> HintedIndices;
};
