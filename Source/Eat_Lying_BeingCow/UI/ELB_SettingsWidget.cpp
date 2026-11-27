#include "ELB_SettingsWidget.h"

#include "../ELB_SaveSubsystem.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"
#include "Engine/GameInstance.h"

void UELB_SettingsWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Settings_Title")), 44, true);
	AddText(Content, UIText(TEXT("Settings_Language")), 26);

	// 언어 이름은 어느 언어 화면에서든 그 언어 글자로 보여 준다.
	UHorizontalBox* LanguageRow = AddRow(Content);
	UButton* KoreanButton = AddButton(*LanguageRow, UIText(TEXT("Language_Korean")), GET_FUNCTION_NAME_CHECKED(UELB_SettingsWidget, HandleKorean));
	UButton* EnglishButton = AddButton(*LanguageRow, UIText(TEXT("Language_English")), GET_FUNCTION_NAME_CHECKED(UELB_SettingsWidget, HandleEnglish));

	const UELB_SaveSubsystem* SaveSubsystem = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UELB_SaveSubsystem>() : nullptr;
	const bool bKorean = SaveSubsystem != nullptr && SaveSubsystem->GetLanguage() == EELB_Language::Korean;
	SetButtonSelected(KoreanButton, bKorean);
	SetButtonSelected(EnglishButton, !bKorean);

	AddButton(Content, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_SettingsWidget, HandleBack));
}

void UELB_SettingsWidget::HandleKorean()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ChangeLanguage(EELB_Language::Korean);
	}
}

void UELB_SettingsWidget::HandleEnglish()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ChangeLanguage(EELB_Language::English);
	}
}

void UELB_SettingsWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}
