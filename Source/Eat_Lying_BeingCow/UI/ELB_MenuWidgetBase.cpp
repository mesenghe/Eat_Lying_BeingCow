#include "ELB_MenuWidgetBase.h"

#include "../ELB_AudioComponent.h"
#include "../ELB_GameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"

namespace
{
	// 세로·가로 목록에 붙인 칸의 여백과 정렬을 맞춘다.
	void ArrangeSlot(UPanelSlot* PanelSlot, bool bOverlay, float VerticalPad = -1.0f)
	{
		if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(PanelSlot))
		{
			const float PadY = VerticalPad >= 0.0f ? VerticalPad : (bOverlay ? 3.0f : 7.0f);
			VerticalSlot->SetPadding(FMargin(0.0f, PadY));
			VerticalSlot->SetHorizontalAlignment(bOverlay ? HAlign_Fill : HAlign_Center);
		}
		else if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(PanelSlot))
		{
			HorizontalSlot->SetPadding(FMargin(6.0f, 0.0f));
			HorizontalSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

APlayerController* UELB_MenuWidgetBase::GetOwningPlayerFor(const AELB_HUD& Hud)
{
	return Hud.GetOwningPlayerController();
}

FText UELB_MenuWidgetBase::UIText(const TCHAR* Key)
{
	return FText::FromStringTable(TEXT("ST_UI"), Key);
}

void UELB_MenuWidgetBase::BuildRoot()
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Content"));

	if (IsCornerOverlay())
	{
		// 플레이 중 표시는 왼쪽 위에 고정 폭 둥근 다크 카드로 두고 클릭이 뒤쪽 게임(가구·음식)으로 지나가게 한다.
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("OverlayCard"));
		Card->SetBrush(ELB_UITheme::GetCornerHudBrush());
		Card->SetPadding(FMargin(18.0f, 13.0f));
		Card->SetContent(Content);

		UWidget* RootChild = Card;
		const float Width = GetOverlayWidth();
		if (Width > 0.0f)
		{
			USizeBox* WidthBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("OverlayWidthBox"));
			WidthBox->SetWidthOverride(Width);
			WidthBox->SetContent(Card);
			RootChild = WidthBox;
		}

		if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(RootChild))
		{
			CanvasSlot->SetAutoSize(true);
			CanvasSlot->SetPosition(FVector2D(24.0f, 24.0f));
			if (IsOverlayOnRight())
			{
				CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
				CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
				CanvasSlot->SetPosition(FVector2D(-24.0f, 24.0f));
			}
		}
		WidgetTree->RootWidget = Canvas;
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		// 전체 화면 메뉴: 반투명 딤 -> 해상도 안전 여백 ScaleBox(DownOnly) -> 둥근 크림 카드(기본은 가운데).
		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		Backdrop->SetBrushColor(GetBackdropColor());
		Backdrop->SetPadding(FMargin(36.0f, 24.0f));
		Backdrop->SetHorizontalAlignment(GetMenuCardAlignment());
		Backdrop->SetVerticalAlignment(VAlign_Center);

		UScaleBox* FitScale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("FitScale"));
		FitScale->SetStretch(EStretch::ScaleToFit);
		FitScale->SetStretchDirection(EStretchDirection::DownOnly);

		UBorder* MainCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MainCard"));
		MainCard->SetBrush(ELB_UITheme::GetMainCardBrush());
		MainCard->SetPadding(FMargin(44.0f, 32.0f));
		MainCard->SetContent(Content);

		FitScale->SetContent(MainCard);
		Backdrop->SetContent(FitScale);
		WidgetTree->RootWidget = Backdrop;
	}

	BuildContent(*Content);
}

UTextBlock* UELB_MenuWidgetBase::AddText(UPanelWidget& Parent, const FText& Text, int32 Size, bool bBold, float WrapWidth)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TextBlock->SetText(Text);
	TextBlock->SetColorAndOpacity(FSlateColor(IsCornerOverlay() ? ELB_UITheme::GetOverlayTextColor() : ELB_UITheme::GetInkPrimary()));
	TextBlock->SetJustification(IsCornerOverlay() ? ETextJustify::Left : ETextJustify::Center);
	if (WrapWidth > 0.0f)
	{
		TextBlock->SetWrapTextAt(WrapWidth);
	}
	else if (IsCornerOverlay())
	{
		TextBlock->SetAutoWrapText(true);
	}
	if (const AELB_HUD* Hud = GetHud())
	{
		TextBlock->SetFont(Hud->GetFont(Size, bBold));
	}
	ArrangeSlot(Parent.AddChild(TextBlock), IsCornerOverlay());
	return TextBlock;
}

UVerticalBox* UELB_MenuWidgetBase::AddSectionCard(UPanelWidget& Parent, float MinWidth)
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	if (MinWidth > 0.0f)
	{
		SizeBox->SetMinDesiredWidth(MinWidth);
	}

	UBorder* SectionBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	SectionBorder->SetBrush(ELB_UITheme::GetSectionCardBrush());
	SectionBorder->SetPadding(FMargin(24.0f, 16.0f));

	UVerticalBox* SectionContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	SectionBorder->SetContent(SectionContent);
	SizeBox->SetContent(SectionBorder);

	ArrangeSlot(Parent.AddChild(SizeBox), IsCornerOverlay(), 10.0f);
	return SectionContent;
}

UButton* UELB_MenuWidgetBase::AddButton(UPanelWidget& Parent, const FText& Label, FName HandlerName,
	int32 Size, EELB_ButtonTone Tone, float MinWidth)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor::White);
	Button->SetStyle(ELB_UITheme::GetButtonStyle(Tone));

	UTextBlock* LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelText->SetText(Label);
	LabelText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkPrimary()));
	LabelText->SetJustification(ETextJustify::Center);
	if (const AELB_HUD* Hud = GetHud())
	{
		LabelText->SetFont(Hud->GetFont(Size, true));
	}
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->SetContent(LabelText)))
	{
		LabelSlot->SetPadding(FMargin(6.0f, 2.0f));
		LabelSlot->SetHorizontalAlignment(HAlign_Center);
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}

	Button->OnClicked.AddDynamic(this, &UELB_MenuWidgetBase::HandleAnyButtonClicked);

	FScriptDelegate Handler;
	Handler.BindUFunction(this, HandlerName);
	Button->OnClicked.Add(Handler);

	UWidget* ChildToAttach = Button;
	if (MinWidth > 0.0f)
	{
		USizeBox* WidthBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		WidthBox->SetMinDesiredWidth(MinWidth);
		WidthBox->SetContent(Button);
		ChildToAttach = WidthBox;
	}

	ArrangeSlot(Parent.AddChild(ChildToAttach), IsCornerOverlay());
	return Button;
}

UHorizontalBox* UELB_MenuWidgetBase::AddRow(UPanelWidget& Parent)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ArrangeSlot(Parent.AddChild(Row), IsCornerOverlay(), 8.0f);
	return Row;
}

void UELB_MenuWidgetBase::HandleAnyButtonClicked()
{
	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	if (UELB_AudioComponent* AudioComp = GameMode != nullptr ? GameMode->GetAudioComponent() : nullptr)
	{
		AudioComp->PlayButtonClickSound();
	}
}

void UELB_MenuWidgetBase::SetButtonSelected(UButton* Button, bool bSelected)
{
	if (Button != nullptr)
	{
		Button->SetBackgroundColor(FLinearColor::White);
		Button->SetStyle(ELB_UITheme::GetButtonStyle(bSelected ? EELB_ButtonTone::Selected : EELB_ButtonTone::Secondary));
	}
}
