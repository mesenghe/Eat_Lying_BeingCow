#include "ELB_ProfileWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

namespace
{
	// 설날 날짜표(DT_LunarNewYear)가 시작하는 해. 그 전 생년은 받지 않는다(GDD 9번 데이터).
	constexpr int32 MinBirthYear = 1920;
}

void UELB_ProfileWidget::BuildContent(UVerticalBox& Content)
{
	if (const AELB_HUD* Hud = GetHud())
	{
		Profile = Hud->GetLastProfile();
	}

	const FDateTime Today = FDateTime::Today();
	AddText(Content, UIText(TEXT("Profile_Title")), 44, true);

	AddText(Content, UIText(TEXT("Profile_BirthDate")), 24);
	UHorizontalBox* DateRow = AddRow(Content);
	YearBox = AddNumberBox(*DateRow, MinBirthYear, Today.GetYear(), Profile.BirthYear, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleYearChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Year")), 22);
	MonthBox = AddNumberBox(*DateRow, 1, 12, Profile.BirthMonth, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleMonthChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Month")), 22);
	DayBox = AddNumberBox(*DateRow, 1, 31, Profile.BirthDay, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleDayChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Day")), 22);

	AddText(Content, UIText(TEXT("Profile_Gender")), 24);
	UHorizontalBox* GenderRow = AddRow(Content);
	FemaleButton = AddButton(*GenderRow, UIText(TEXT("Gender_Female")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleFemale), 22);
	MaleButton = AddButton(*GenderRow, UIText(TEXT("Gender_Male")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleMale), 22);

	AddText(Content, UIText(TEXT("Profile_YearBasis")), 24);
	UHorizontalBox* BasisRow = AddRow(Content);
	SolarButton = AddButton(*BasisRow, UIText(TEXT("Basis_Solar")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleSolarBasis), 22);
	LunarButton = AddButton(*BasisRow, UIText(TEXT("Basis_Lunar")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleLunarBasis), 22);

	ErrorText = AddText(Content, UIText(TEXT("Profile_InvalidDate")), 22);
	ErrorText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.3f)));
	AddText(Content, UIText(TEXT("Profile_PrivacyNotice")), 18);

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleBack));
	AddButton(*ButtonRow, UIText(TEXT("Profile_Random")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleRandom));
	NextButton = AddButton(*ButtonRow, UIText(TEXT("Common_Next")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleNext));

	RefreshState();
}

USpinBox* UELB_ProfileWidget::AddNumberBox(UPanelWidget& Parent, int32 MinValue, int32 MaxValue, int32 Value, FName HandlerName)
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SizeBox->SetWidthOverride(MinValue >= 1000 ? 110.0f : 70.0f);
	SizeBox->SetHeightOverride(44.0f);

	USpinBox* SpinBox = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass());
	SpinBox->SetMinValue(MinValue);
	SpinBox->SetMaxValue(MaxValue);
	SpinBox->SetMinSliderValue(MinValue);
	SpinBox->SetMaxSliderValue(MaxValue);
	SpinBox->SetDelta(1.0f);
	SpinBox->SetAlwaysUsesDeltaSnap(true);
	SpinBox->SetMinFractionalDigits(0);
	SpinBox->SetMaxFractionalDigits(0);
	SpinBox->SetValue(FMath::Clamp(Value, MinValue, MaxValue));
	SpinBox->SetForegroundColor(FSlateColor(FLinearColor::Black));
	if (const AELB_HUD* Hud = GetHud())
	{
		SpinBox->SetFont(Hud->GetFont(24, true));
	}

	FScriptDelegate Handler;
	Handler.BindUFunction(this, HandlerName);
	SpinBox->OnValueChanged.Add(Handler);

	SizeBox->SetContent(SpinBox);
	if (UHorizontalBoxSlot* BoxSlot = Cast<UHorizontalBoxSlot>(Parent.AddChild(SizeBox)))
	{
		BoxSlot->SetVerticalAlignment(VAlign_Center);
		BoxSlot->SetPadding(FMargin(8.0f, 0.0f, 2.0f, 0.0f));
	}
	return SpinBox;
}

bool UELB_ProfileWidget::IsBirthDateValid() const
{
	if (!FDateTime::Validate(Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay, 0, 0, 0, 0))
	{
		return false;
	}
	return FDateTime(Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay) <= FDateTime::Today() && Profile.BirthYear >= MinBirthYear;
}

void UELB_ProfileWidget::RefreshState()
{
	SetButtonSelected(FemaleButton, Profile.Gender == EELB_Gender::Female);
	SetButtonSelected(MaleButton, Profile.Gender == EELB_Gender::Male);
	SetButtonSelected(SolarButton, Profile.YearBasis == EELB_ZodiacYearBasis::SolarYear);
	SetButtonSelected(LunarButton, Profile.YearBasis == EELB_ZodiacYearBasis::LunarNewYear);

	const bool bValid = IsBirthDateValid();
	ErrorText->SetVisibility(bValid ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	NextButton->SetIsEnabled(bValid);
}

void UELB_ProfileWidget::HandleYearChanged(float Value)
{
	Profile.BirthYear = FMath::RoundToInt(Value);
	RefreshState();
}

void UELB_ProfileWidget::HandleMonthChanged(float Value)
{
	Profile.BirthMonth = FMath::RoundToInt(Value);
	RefreshState();
}

void UELB_ProfileWidget::HandleDayChanged(float Value)
{
	Profile.BirthDay = FMath::RoundToInt(Value);
	RefreshState();
}

void UELB_ProfileWidget::HandleFemale()
{
	Profile.Gender = EELB_Gender::Female;
	RefreshState();
}

void UELB_ProfileWidget::HandleMale()
{
	Profile.Gender = EELB_Gender::Male;
	RefreshState();
}

void UELB_ProfileWidget::HandleSolarBasis()
{
	Profile.YearBasis = EELB_ZodiacYearBasis::SolarYear;
	RefreshState();
}

void UELB_ProfileWidget::HandleLunarBasis()
{
	Profile.YearBasis = EELB_ZodiacYearBasis::LunarNewYear;
	RefreshState();
}

// 생년월일 입력이 부담스러운 사람을 위한 무작위 입력(GDD 12번). 실제로 있는 날짜만 고른다.
void UELB_ProfileWidget::HandleRandom()
{
	const int32 Year = FMath::RandRange(1950, FMath::Min(2015, FDateTime::Today().GetYear()));
	const int32 Month = FMath::RandRange(1, 12);
	Profile.BirthYear = Year;
	Profile.BirthMonth = Month;
	Profile.BirthDay = FMath::RandRange(1, FDateTime::DaysInMonth(Year, Month));
	Profile.Gender = FMath::RandBool() ? EELB_Gender::Female : EELB_Gender::Male;
	Profile.YearBasis = FMath::RandBool() ? EELB_ZodiacYearBasis::SolarYear : EELB_ZodiacYearBasis::LunarNewYear;

	YearBox->SetValue(Profile.BirthYear);
	MonthBox->SetValue(Profile.BirthMonth);
	DayBox->SetValue(Profile.BirthDay);
	RefreshState();
}

void UELB_ProfileWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}

void UELB_ProfileWidget::HandleNext()
{
	if (!IsBirthDateValid())
	{
		return;
	}
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowFortune(Profile);
	}
}
