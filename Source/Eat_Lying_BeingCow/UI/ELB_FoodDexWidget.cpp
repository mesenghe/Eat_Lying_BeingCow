#include "ELB_FoodDexWidget.h"

#include "../ELB_GameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_FoodInfoWidget.h"
#include "ELB_HUD.h"

namespace
{
	constexpr int32 FoodDexColumns = 11;
}

void UELB_FoodDexWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("FoodDex_Title")), ELB_UITheme::ScreenTitleSize, true);

	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	Grid->SetSlotPadding(FMargin(5.0f, 5.0f));
	if (UVerticalBoxSlot* GridSlot = Cast<UVerticalBoxSlot>(Content.AddChild(Grid)))
	{
		GridSlot->SetPadding(FMargin(0.0f, 6.0f));
		GridSlot->SetHorizontalAlignment(HAlign_Center);
	}

	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	const TArray<FName> RowNames = GameMode != nullptr ? GameMode->GetFoodRowNamesByCategory() : TArray<FName>();
	for (int32 Index = 0; Index < RowNames.Num(); ++Index)
	{
		const FELB_FoodRow* Food = GameMode->FindFood(RowNames[Index]);
		if (Food == nullptr)
		{
			continue;
		}

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(150.0f);
		CardSize->SetMinDesiredHeight(186.0f);
		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Card->SetBrush(ELB_UITheme::GetDexFoundCardBrush());
		Card->SetPadding(FMargin(6.0f, 6.0f));
		UVerticalBox* CardBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

		auto AddCentered = [CardBox](UWidget* Widget, float TopPad)
		{
			if (UVerticalBoxSlot* CardSlot = Cast<UVerticalBoxSlot>(CardBox->AddChild(Widget)))
			{
				CardSlot->SetHorizontalAlignment(HAlign_Center);
				CardSlot->SetPadding(FMargin(0.0f, TopPad, 0.0f, 0.0f));
			}
		};
		auto MakeText = [this, Hud](const FText& Text, int32 Size, const FLinearColor& Color)
		{
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Text);
			Label->SetJustification(ETextJustify::Center);
			Label->SetWrapTextAt(136.0f);
			Label->SetColorAndOpacity(FSlateColor(Color));
			Label->SetFont(Hud->GetFont(Size, true));
			return Label;
		};

		AddCentered(ELB_FoodVisuals::MakeImage(*WidgetTree, ELB_FoodVisuals::LoadFood(RowNames[Index]), FVector2D(84.0f, 84.0f)), 0.0f);
		AddCentered(MakeText(Food->DisplayName, 17, ELB_UITheme::GetInkPrimary()), 1.0f);

		// 국기와 나라 이름. 두 계열이면 두 줄로 적는다.
		for (const EELB_CowCategory Category : Food->Tags)
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UHorizontalBoxSlot* FlagSlot = Cast<UHorizontalBoxSlot>(Row->AddChild(
				ELB_FoodVisuals::MakeImage(*WidgetTree, ELB_FoodVisuals::LoadFlag(Category), FVector2D(27.0f, 18.0f)))))
			{
				FlagSlot->SetVerticalAlignment(VAlign_Center);
				FlagSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
			}
			Row->AddChild(MakeText(ELB_FoodVisuals::GetCountryName(Category), 14, ELB_UITheme::GetInkSecondary()));
			AddCentered(Row, 2.0f);
		}

		Card->SetContent(CardBox);
		CardSize->SetContent(Card);
		if (UUniformGridSlot* Cell = Grid->AddChildToUniformGrid(CardSize, Index / FoodDexColumns, Index % FoodDexColumns))
		{
			Cell->SetHorizontalAlignment(HAlign_Center);
			Cell->SetVerticalAlignment(VAlign_Fill);
		}
	}

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("FoodDex_ToCows")), GET_FUNCTION_NAME_CHECKED(UELB_FoodDexWidget, HandleCowDex),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Primary, 200.0f);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_FoodDexWidget, HandleBack),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 180.0f);
}

void UELB_FoodDexWidget::HandleCowDex()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowCowDex();
	}
}

void UELB_FoodDexWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}
