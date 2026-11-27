#include "ELB_TargetSelectWidget.h"

#include "../ELB_GameMode.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

namespace
{
	// 한 줄에 놓을 소 버튼 수.
	constexpr int32 CowsPerRow = 2;
}

void UELB_TargetSelectWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Target_Title")), 44, true);
	AddText(Content, UIText(TEXT("Target_Hint")), 22);

	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	const TArray<FELB_CowRow> Cows = GameMode != nullptr ? GameMode->GetCowRows() : TArray<FELB_CowRow>();

	UHorizontalBox* Row = nullptr;
	for (int32 Index = 0; Index < Cows.Num(); ++Index)
	{
		if (Index % CowsPerRow == 0)
		{
			Row = AddRow(Content);
		}
		const FText Label = FText::Format(UIText(TEXT("CowWithCountry")), Cows[Index].CowName, Cows[Index].Country);
		CowButtons.Add(AddButton(*Row, Label, GET_FUNCTION_NAME_CHECKED(UELB_TargetSelectWidget, HandleCowClicked), 24));
		ButtonCategories.Add(Cows[Index].Category);
	}

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_TargetSelectWidget, HandleBack));
	StartButton = AddButton(*ButtonRow, UIText(TEXT("Fortune_Start")), GET_FUNCTION_NAME_CHECKED(UELB_TargetSelectWidget, HandleStart), 30);

	RefreshState();
}

void UELB_TargetSelectWidget::RefreshState()
{
	for (int32 Index = 0; Index < CowButtons.Num(); ++Index)
	{
		SetButtonSelected(CowButtons[Index], SelectedCategory.IsSet() && SelectedCategory.GetValue() == ButtonCategories[Index]);
	}
	StartButton->SetIsEnabled(SelectedCategory.IsSet());
}

void UELB_TargetSelectWidget::HandleCowClicked()
{
	for (int32 Index = 0; Index < CowButtons.Num(); ++Index)
	{
		if (CowButtons[Index]->IsHovered())
		{
			SelectedCategory = ButtonCategories[Index];
			break;
		}
	}
	RefreshState();
}

void UELB_TargetSelectWidget::HandleStart()
{
	AELB_HUD* Hud = GetHud();
	if (Hud != nullptr && SelectedCategory.IsSet())
	{
		Hud->StartRun(Profile, SelectedCategory.GetValue());
	}
}

void UELB_TargetSelectWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowFortune(Profile);
	}
}
