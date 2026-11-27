// 프로필 입력 화면: 양력 생년월일, 성별, 띠 계산 기준을 고른다. 없는 날짜나 미래 날짜면 다음으로 넘어가지 않는다. 입력값은 그 판에서만 쓰고 저장하지 않는다.

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameTypes.h"
#include "ELB_MenuWidgetBase.h"
#include "ELB_ProfileWidget.generated.h"

class UButton;
class USpinBox;
class UTextBlock;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_ProfileWidget : public UELB_MenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void BuildContent(UVerticalBox& Content) override;

private:
	// 연·월·일 입력 칸 하나를 만든다.
	USpinBox* AddNumberBox(UPanelWidget& Parent, int32 MinValue, int32 MaxValue, int32 Value, FName HandlerName);

	// 고른 값에 맞춰 버튼 색, 오류 문구, 다음 버튼을 갱신한다.
	void RefreshState();

	// 날짜가 실제로 있고 오늘보다 늦지 않은지.
	bool IsBirthDateValid() const;

	UFUNCTION()
	void HandleYearChanged(float Value);

	UFUNCTION()
	void HandleMonthChanged(float Value);

	UFUNCTION()
	void HandleDayChanged(float Value);

	UFUNCTION()
	void HandleFemale();

	UFUNCTION()
	void HandleMale();

	UFUNCTION()
	void HandleSolarBasis();

	UFUNCTION()
	void HandleLunarBasis();

	UFUNCTION()
	void HandleRandom();

	UFUNCTION()
	void HandleBack();

	UFUNCTION()
	void HandleNext();

	FELB_PlayerProfile Profile;

	UPROPERTY(Transient)
	TObjectPtr<USpinBox> YearBox;

	UPROPERTY(Transient)
	TObjectPtr<USpinBox> MonthBox;

	UPROPERTY(Transient)
	TObjectPtr<USpinBox> DayBox;

	UPROPERTY(Transient)
	TObjectPtr<UButton> FemaleButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> MaleButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> SolarButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> LunarButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> NextButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ErrorText;
};
