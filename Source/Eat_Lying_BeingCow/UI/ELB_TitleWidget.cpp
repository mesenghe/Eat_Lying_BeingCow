#include "ELB_TitleWidget.h"

#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

void UELB_TitleWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Title_GameName")), 56, true);
	AddText(Content, UIText(TEXT("Title_Tagline")), 22);
	AddButton(Content, UIText(TEXT("Title_Start")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleStart), 30);
	UButton* CowDexButton = AddButton(Content, UIText(TEXT("Title_CowDex")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleCowDex), 30);
	CowDexButton->SetIsEnabled(false);
	AddButton(Content, UIText(TEXT("Title_Settings")), GET_FUNCTION_NAME_CHECKED(UELB_TitleWidget, HandleSettings), 30);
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
}

void UELB_TitleWidget::HandleSettings()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowSettings();
	}
}
