#include "ELB_ResultCardWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"
#include "../ELB_TransformComponent.h"

namespace
{
	constexpr int32 ResultNameSize = 42;

	// 두 줄 이름에서 가장 긴 줄이 카드 너비 안에 들어가는 크기.
	constexpr int32 TwoLineResultNameSize = 30;

	// 마우스를 1픽셀 끌 때 도는 각도(도).
	constexpr float DragYawPerPixel = 0.5f;
}

void UELB_ResultCardWidget::BuildContent(UVerticalBox& Content)
{
	UTextBlock* HeaderText = AddText(Content, UIText(TEXT("Result_Title")), ELB_UITheme::BodySize, true);
	HeaderText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	UTextBlock* NameText = AddText(Content, Summary.ResultName, Summary.bTwoLineName ? TwoLineResultNameSize : ResultNameSize, true, 680.0f);
	NameText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkAccent()));

	UVerticalBox* InfoCard = AddSectionCard(Content, 560.0f);

	AddText(*InfoCard, Summary.Comment, ELB_UITheme::BodySize, false, 580.0f);

	if (Summary.RecordChange == EELB_DexRecordChange::NewFound)
	{
		AddText(*InfoCard, UIText(TEXT("Result_NewFound")), ELB_UITheme::EmphasisSize, true)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSuccess()));
	}

	AddText(Content, UIText(TEXT("Result_DragHint")), ELB_UITheme::CaptionSize)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	AddButton(Content, UIText(TEXT("Result_PlayAgain")), GET_FUNCTION_NAME_CHECKED(UELB_ResultCardWidget, HandlePlayAgain),
		ELB_UITheme::EmphasisSize, EELB_ButtonTone::Primary, 240.0f);
}

void UELB_ResultCardWidget::HandlePlayAgain()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->RestartGame();
	}
}

FReply UELB_ResultCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		LastDragPosition = FVector2D(InMouseEvent.GetScreenSpacePosition());
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UELB_ResultCardWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!HasMouseCapture())
	{
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}

	const AELB_GameMode* GameMode = GetHud() != nullptr ? GetHud()->GetGameMode() : nullptr;
	if (GameMode != nullptr && GameMode->GetTransformComponent() != nullptr)
	{
		// 오른쪽으로 끌면 앞쪽 면이 오른쪽으로 돌아간다.
		const FVector2D Position(InMouseEvent.GetScreenSpacePosition());
		GameMode->GetTransformComponent()->RotateResult(-(Position.X - LastDragPosition.X) * DragYawPerPixel);
		LastDragPosition = Position;
	}
	return FReply::Handled();
}

FReply UELB_ResultCardWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (HasMouseCapture() && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}
