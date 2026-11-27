#include "ELB_MenuWidgetBase.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"

namespace
{
	const FLinearColor BackgroundColor(0.02f, 0.02f, 0.03f, 0.88f);
	const FLinearColor ButtonColor(0.35f, 0.35f, 0.38f, 1.0f);
	const FLinearColor SelectedButtonColor(1.0f, 0.75f, 0.2f, 1.0f);

	const FLinearColor OverlayBackgroundColor(0.02f, 0.02f, 0.03f, 0.6f);

	// 세로·가로 목록에 붙인 칸의 여백과 정렬을 맞춘다. 전체 화면 메뉴는 가운데, 구석 표시는 왼쪽 정렬이다.
	void ArrangeSlot(UPanelSlot* PanelSlot, bool bOverlay)
	{
		if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(PanelSlot))
		{
			VerticalSlot->SetPadding(bOverlay ? FMargin(0.0f, 3.0f) : FMargin(0.0f, 8.0f));
			VerticalSlot->SetHorizontalAlignment(bOverlay ? HAlign_Left : HAlign_Center);
		}
		else if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(PanelSlot))
		{
			HorizontalSlot->SetPadding(FMargin(8.0f, 0.0f));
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

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Content"));
	Background->SetContent(Content);

	if (IsCornerOverlay())
	{
		// 플레이 중 표시는 왼쪽 위에 작게 두고, 클릭이 뒤쪽 게임(가구·음식)으로 지나가게 한다.
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
		Background->SetBrushColor(OverlayBackgroundColor);
		Background->SetPadding(FMargin(16.0f, 10.0f));
		if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Background))
		{
			CanvasSlot->SetAutoSize(true);
			CanvasSlot->SetPosition(FVector2D(24.0f, 24.0f));
		}
		WidgetTree->RootWidget = Canvas;
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Background->SetBrushColor(BackgroundColor);
		Background->SetHorizontalAlignment(HAlign_Center);
		Background->SetVerticalAlignment(VAlign_Center);
		WidgetTree->RootWidget = Background;
	}

	BuildContent(*Content);
}

UTextBlock* UELB_MenuWidgetBase::AddText(UPanelWidget& Parent, const FText& Text, int32 Size, bool bBold)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TextBlock->SetText(Text);
	TextBlock->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TextBlock->SetJustification(IsCornerOverlay() ? ETextJustify::Left : ETextJustify::Center);
	if (const AELB_HUD* Hud = GetHud())
	{
		TextBlock->SetFont(Hud->GetFont(Size, bBold));
	}
	ArrangeSlot(Parent.AddChild(TextBlock), IsCornerOverlay());
	return TextBlock;
}

UButton* UELB_MenuWidgetBase::AddButton(UPanelWidget& Parent, const FText& Label, FName HandlerName, int32 Size)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(ButtonColor);

	UTextBlock* LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelText->SetText(Label);
	LabelText->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	if (const AELB_HUD* Hud = GetHud())
	{
		LabelText->SetFont(Hud->GetFont(Size, true));
	}
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->SetContent(LabelText)))
	{
		LabelSlot->SetPadding(FMargin(28.0f, 6.0f));
	}

	FScriptDelegate Handler;
	Handler.BindUFunction(this, HandlerName);
	Button->OnClicked.Add(Handler);

	ArrangeSlot(Parent.AddChild(Button), IsCornerOverlay());
	return Button;
}

UHorizontalBox* UELB_MenuWidgetBase::AddRow(UPanelWidget& Parent)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ArrangeSlot(Parent.AddChild(Row), IsCornerOverlay());
	return Row;
}

void UELB_MenuWidgetBase::SetButtonSelected(UButton* Button, bool bSelected)
{
	if (Button != nullptr)
	{
		Button->SetBackgroundColor(bSelected ? SelectedButtonColor : ButtonColor);
	}
}
