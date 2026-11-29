#include "ELB_FoodLabelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "ELB_HUD.h"
#include "ELB_UITheme.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UELB_FoodLabelWidget* UELB_FoodLabelWidget::Create(UWorld* World, const FText& InitialText)
{
	if (World == nullptr)
	{
		return nullptr;
	}

	UELB_FoodLabelWidget* Widget = CreateWidget<UELB_FoodLabelWidget>(World, UELB_FoodLabelWidget::StaticClass());
	if (Widget != nullptr)
	{
		Widget->BuildLabelTree(InitialText);
	}
	return Widget;
}

void UELB_FoodLabelWidget::BuildLabelTree(const FText& InitialText)
{
	if (WidgetTree == nullptr)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetBrush(ELB_UITheme::GetFoodLabelBrush());
	Background->SetPadding(FMargin(7.0f, 2.0f));

	LabelTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelText"));
	LabelTextBlock->SetText(InitialText);
	LabelTextBlock->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetOverlayTextColor()));
	LabelTextBlock->SetJustification(ETextJustify::Center);
	RefreshFont();

	Background->SetContent(LabelTextBlock);
	WidgetTree->RootWidget = Background;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UELB_FoodLabelWidget::SetLabelText(const FText& InText)
{
	if (LabelTextBlock != nullptr)
	{
		RefreshFont();
		LabelTextBlock->SetText(InText);
	}
}

void UELB_FoodLabelWidget::RefreshFont()
{
	if (LabelTextBlock == nullptr)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const APlayerController* PC = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (const AELB_HUD* Hud = PC != nullptr ? PC->GetHUD<AELB_HUD>() : nullptr)
	{
		LabelTextBlock->SetFont(Hud->GetFont(13, true));
	}
}
