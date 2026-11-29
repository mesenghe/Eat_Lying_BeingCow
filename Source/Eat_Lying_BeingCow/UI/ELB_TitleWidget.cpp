#include "ELB_TitleWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"
#include "Kismet/KismetSystemLibrary.h"

void UELB_TitleWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Title_GameName")), ELB_UITheme::HeroTitleSize, true);
	UTextBlock* Tagline = AddText(Content, UIText(TEXT("Title_Tagline")), ELB_UITheme::BodySize, false, 560.0f);
	Tagline->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	UVerticalBox* MenuBox = AddSectionCard(Content, 340.0f);
	AddButton(*MenuBox, UIText(TEXT("Title_Start")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleStart),
		ELB_UITheme::EmphasisSize, EELB_ButtonTone::Primary, 260.0f);
	AddButton(*MenuBox, UIText(TEXT("Title_CowDex")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleCowDex),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 260.0f);
	AddButton(*MenuBox, UIText(TEXT("Title_Settings")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleSettings),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 260.0f);
	AddButton(*MenuBox, UIText(TEXT("Title_Quit")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleQuit),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 260.0f);
}

void UELB_TitleWidget::HandleStart()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowProfile();
	}
}

void UELB_TitleWidget::HandleCowDex()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowCowDex();
	}
}

void UELB_TitleWidget::HandleSettings()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowSettings();
	}
}

// 에디터에서는 PIE만 끝난다.
void UELB_TitleWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
