#include "ELB_ResultCardWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

namespace
{
	constexpr int32 ResultNameSize = 42;

	// 두 줄 이름에서 가장 긴 줄이 카드 너비 안에 들어가는 크기.
	constexpr int32 TwoLineResultNameSize = 30;
}

void UELB_ResultCardWidget::BuildContent(UVerticalBox& Content)
{
	UTextBlock* HeaderText = AddText(Content, UIText(TEXT("Result_Title")), ELB_UITheme::BodySize, true);
	HeaderText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	UTextBlock* NameText = AddText(Content, Summary.ResultName, Summary.bTwoLineName ? TwoLineResultNameSize : ResultNameSize, true, 680.0f);
	NameText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkAccent()));

	UVerticalBox* InfoCard = AddSectionCard(Content, 560.0f);

	if (Summary.bShowPurity)
	{
		UTextBlock* PurityText = AddText(*InfoCard, FText::Format(UIText(TEXT("Result_Purity")),
			FText::AsNumber(FMath::RoundToInt(Summary.PurityPercent))), ELB_UITheme::EmphasisSize, true);
		PurityText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkPrimary()));
	}

	AddText(*InfoCard, Summary.Comment, ELB_UITheme::BodySize, false, 580.0f);

	AddRecordLine(*InfoCard);

	AddButton(Content, UIText(TEXT("Result_PlayAgain")), GET_FUNCTION_NAME_CHECKED(UELB_ResultCardWidget, HandlePlayAgain),
		ELB_UITheme::EmphasisSize, EELB_ButtonTone::Primary, 240.0f);
}

void UELB_ResultCardWidget::AddRecordLine(UVerticalBox& InfoCard)
{
	if (Summary.RecordChange == EELB_DexRecordChange::NewFound)
	{
		AddText(InfoCard, UIText(TEXT("Result_NewFound")), ELB_UITheme::EmphasisSize, true)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSuccess()));
	}
	else if (Summary.bShowPurity && Summary.RecordChange == EELB_DexRecordChange::NewBest)
	{
		AddText(InfoCard, UIText(TEXT("Result_NewBest")), ELB_UITheme::EmphasisSize, true)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSuccess()));
	}
	else if (Summary.bShowPurity)
	{
		AddText(InfoCard, FText::Format(UIText(TEXT("Result_BestPurity")), FText::AsNumber(FMath::RoundToInt(Summary.BestPurityPercent))),
			ELB_UITheme::BodySize)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));
	}
}

void UELB_ResultCardWidget::HandlePlayAgain()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->RestartGame();
	}
}
