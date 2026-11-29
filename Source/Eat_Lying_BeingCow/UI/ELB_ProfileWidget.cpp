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
	AddText(Content, UIText(TEXT("Profile_Title")), ELB_UITheme::ScreenTitleSize, true);

	UVerticalBox* FormBox = AddSectionCard(Content, 520.0f);

	UTextBlock* DateLabel = AddText(*FormBox, UIText(TEXT("Profile_BirthDate")), ELB_UITheme::BodySize, true);
	DateLabel->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));
	UHorizontalBox* DateRow = AddRow(*FormBox);
	YearBox = AddNumberBox(*DateRow, MinBirthYear, Today.GetYear(), Profile.BirthYear, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleYearChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Year")), ELB_UITheme::BodySize);
	MonthBox = AddNumberBox(*DateRow, 1, 12, Profile.BirthMonth, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleMonthChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Month")), ELB_UITheme::BodySize);
	DayBox = AddNumberBox(*DateRow, 1, 31, Profile.BirthDay, GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleDayChanged));
	AddText(*DateRow, UIText(TEXT("Profile_Day")), ELB_UITheme::BodySize);

	UTextBlock* GenderLabel = AddText(*FormBox, UIText(TEXT("Profile_Gender")), ELB_UITheme::BodySize, true);
	GenderLabel->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));
	UHorizontalBox* GenderRow = AddRow(*FormBox);
	FemaleButton = AddButton(*GenderRow, UIText(TEXT("Gender_Female")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleFemale),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 184.0f);
	MaleButton = AddButton(*GenderRow, UIText(TEXT("Gender_Male")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleMale),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 184.0f);

	UTextBlock* BasisLabel = AddText(*FormBox, UIText(TEXT("Profile_YearBasis")), ELB_UITheme::BodySize, true);
	BasisLabel->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));
	UHorizontalBox* BasisRow = AddRow(*FormBox);
	SolarButton = AddButton(*BasisRow, UIText(TEXT("Basis_Solar")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleSolarBasis),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 184.0f);
	LunarButton = AddButton(*BasisRow, UIText(TEXT("Basis_Lunar")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleLunarBasis),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 184.0f);

	ErrorText = AddText(Content, UIText(TEXT("Profile_InvalidDate")), ELB_UITheme::CaptionSize, true, 540.0f);
	ErrorText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkError()));

	UTextBlock* PrivacyText = AddText(Content, UIText(TEXT("Profile_PrivacyNotice")), ELB_UITheme::CaptionSize, false, 560.0f);
	PrivacyText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleBack),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 148.0f);
	AddButton(*ButtonRow, UIText(TEXT("Profile_Random")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleRandom),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 148.0f);
	NextButton = AddButton(*ButtonRow, UIText(TEXT("Common_Next")), GET_FUNCTION_NAME_CHECKED(UELB_ProfileWidget, HandleNext),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Primary, 168.0f);

	RefreshState();
}

USpinBox* UELB_ProfileWidget::AddNumberBox(UPanelWidget& Parent, int32 MinValue, int32 MaxValue, int32 Value, FName HandlerName)
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SizeBox->SetWidthOverride(MinValue >= 1000 ? 118.0f : 78.0f);
	SizeBox->SetHeightOverride(46.0f);

	USpinBox* SpinBox = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass());
	SpinBox->SetWidgetStyle(ELB_UITheme::GetSpinBoxStyle());
	SpinBox->SetMinValue(MinValue);
	SpinBox->SetMaxValue(MaxValue);
	SpinBox->SetMinSliderValue(MinValue);
	SpinBox->SetMaxSliderValue(MaxValue);
	SpinBox->SetDelta(1.0f);
	SpinBox->SetAlwaysUsesDeltaSnap(true);
	SpinBox->SetMinFractionalDigits(0);
	SpinBox->SetMaxFractionalDigits(0);
	SpinBox->SetValue(FMath::Clamp(Value, MinValue, MaxValue));
	SpinBox->SetJustification(ETextJustify::Center);
	SpinBox->SetForegroundColor(FSlateColor(ELB_UITheme::GetInkPrimary()));
	if (const AELB_HUD* Hud = GetHud())
	{
		SpinBox->SetFont(Hud->GetFont(ELB_UITheme::ButtonTextSize, true));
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

void UELB_ProfileWidget::HandleRandom()
{
	const int32 MaxYear = FDateTime::Today().GetYear() - 1;
	Profile.BirthYear = FMath::RandRange(1960, FMath::Max(1960, MaxYear));
	Profile.BirthMonth = FMath::RandRange(1, 12);
	Profile.BirthDay = FMath::RandRange(1, FDateTime::DaysInMonth(Profile.BirthYear, Profile.BirthMonth));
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
	AELB_HUD* Hud = GetHud();
	if (Hud != nullptr && IsBirthDateValid())
	{
		Hud->ShowFortune(Profile);
	}
}
