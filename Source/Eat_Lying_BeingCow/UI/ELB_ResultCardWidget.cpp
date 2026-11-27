#include "ELB_ResultCardWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

void UELB_ResultCardWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Result_Title")), 30);
	UTextBlock* NameText = AddText(Content, Summary.ResultName, 52, true);
	NameText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.35f)));

	if (Summary.bShowPurity)
	{
		AddText(Content, FText::Format(UIText(TEXT("Result_Purity")), FText::AsNumber(FMath::RoundToInt(Summary.PurityPercent))), 30);
	}

	AddText(Content, Summary.Comment, 26);
	AddText(Content, FText::Format(UIText(TEXT("Result_Target")), Summary.TargetName), 24);
	AddText(Content, UIText(Summary.bTargetAchieved ? TEXT("Result_TargetAchieved") : TEXT("Result_TargetMissed")), 28, true);

	AddButton(Content, UIText(TEXT("Result_PlayAgain")), GET_FUNCTION_NAME_CHECKED(UELB_ResultCardWidget, HandlePlayAgain), 30);
}

void UELB_ResultCardWidget::HandlePlayAgain()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->RestartGame();
	}
}
