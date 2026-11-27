// 목표 소 선택 화면: 1차 소 8종의 이름과 나라 중 되고 싶은 소를 하나 고르면 끼니를 시작할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameTypes.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_TargetSelectWidget.generated.h"

class UButton;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_TargetSelectWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

public:
	// 화면을 만들기 전에 이번 판의 프로필을 넘긴다(시작할 때 함께 넘김).
	void SetProfile(const FELB_PlayerProfile& InProfile) { Profile = InProfile; }

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	// 소 버튼 중 하나를 눌렀다. 마우스가 올라가 있는 버튼이 누른 버튼이다.
	UFUNCTION()
	void HandleCowClicked();

	UFUNCTION()
	void HandleStart();

	UFUNCTION()
	void HandleBack();

	void RefreshState();

	FELB_PlayerProfile Profile;

	// 소 버튼과 같은 순서의 계열.
	TArray<EELB_CowCategory> ButtonCategories;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> CowButtons;

	UPROPERTY(Transient)
	TObjectPtr<UButton> StartButton;

	TOptional<EELB_CowCategory> SelectedCategory;
};
