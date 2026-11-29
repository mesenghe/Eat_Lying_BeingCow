#include "ELB_TableViewButtonWidget.h"

#include "../ELB_AudioComponent.h"
#include "../ELB_GameMode.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "ELB_HUD.h"
#include "ELB_UITheme.h"
#include "GameFramework/PlayerController.h"

UELB_TableViewButtonWidget* UELB_TableViewButtonWidget::Create(AELB_HUD& Hud)
{
	UELB_TableViewButtonWidget* Widget = CreateWidget<UELB_TableViewButtonWidget>(Hud.GetOwningPlayerController(), UELB_TableViewButtonWidget::StaticClass());
	if (Widget == nullptr)
	{
		return nullptr;
	}

	Widget->OwnerHud = &Hud;
	if (Widget->WidgetTree == nullptr)
	{
		Widget->WidgetTree = NewObject<UWidgetTree>(Widget, TEXT("WidgetTree"), RF_Transient);
	}
	UButton* Button = Widget->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->SetBackgroundColor(FLinearColor::White);
	Button->SetStyle(ELB_UITheme::GetButtonStyle(EELB_ButtonTone::Primary));
	Button->OnClicked.AddDynamic(Widget, &UELB_TableViewButtonWidget::HandleClicked);

	Widget->Label = Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Widget->Label->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkPrimary()));
	Widget->Label->SetFont(Hud.GetFont(20, true));
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->SetContent(Widget->Label)))
	{
		LabelSlot->SetPadding(FMargin(8.0f, 2.0f));
	}
	Widget->WidgetTree->RootWidget = Button;
	Widget->SetZoomed(false);
	return Widget;
}

void UELB_TableViewButtonWidget::SetZoomed(bool bZoomed)
{
	Label->SetText(FText::FromStringTable(TEXT("ST_UI"), bZoomed ? TEXT("Table_ZoomOut") : TEXT("Table_ZoomIn")));
}

// 버튼이 키보드 초점을 가져가면 Tab 같은 게임 키가 듣지 않으므로 초점을 게임으로 돌려준다.
void UELB_TableViewButtonWidget::HandleClicked()
{
	const AELB_GameMode* GameMode = OwnerHud.IsValid() ? OwnerHud->GetGameMode() : nullptr;
	if (GameMode != nullptr && GameMode->GetAudioComponent() != nullptr)
	{
		GameMode->GetAudioComponent()->PlayButtonClickSound();
	}
	UWidgetBlueprintLibrary::SetFocusToGameViewport();
	OnToggle.ExecuteIfBound();
}
