// 식탁의 음식 접시 위에 띄우는 작은 이름표 위젯. 클릭 입력은 가로채지 않고 뒤쪽 접시·카드로 통과시킨다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ELB_FoodLabelWidget.generated.h"

class UTextBlock;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_FoodLabelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 위젯 트리를 갖춘 음식 이름표 위젯을 만든다.
	static UELB_FoodLabelWidget* Create(UWorld* World, const FText& InitialText);

	// 표시할 문구와 현재 HUD 글꼴을 갱신한다.
	void SetLabelText(const FText& InText);

private:
	void BuildLabelTree(const FText& InitialText);
	void RefreshFont();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LabelTextBlock;
};
