// 설정 화면: 한국어 / English 중 화면 언어를 고른다. 고르면 바로 저장되고 화면이 새 언어로 다시 그려진다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_SettingsWidget.generated.h"

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_SettingsWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	UFUNCTION()
	void HandleKorean();

	UFUNCTION()
	void HandleEnglish();

	UFUNCTION()
	void HandleBack();
};
