#include "ELB_EatenListWidget.h"

#include "../ELB_GameMode.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_FoodInfoWidget.h"
#include "ELB_HUD.h"

namespace
{
	constexpr int32 MealsPerDay = 3;
	const TCHAR* const MealKeys[] = { TEXT("Hud_Breakfast"), TEXT("Hud_Lunch"), TEXT("Hud_Dinner") };
}

void UELB_EatenListWidget::BuildContent(UVerticalBox& Content)
{
	AddButton(Content, UIText(TEXT("Eaten_Title")), GET_FUNCTION_NAME_CHECKED(UELB_EatenListWidget, HandleToggle), 18);
	ListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ListBox->SetVisibility(ESlateVisibility::Collapsed);
	Content.AddChild(ListBox);

	// 펼쳐 둔 채로도 뒤쪽 방을 클릭할 수 있게, 제목 버튼을 뺀 나머지는 클릭을 통과시킨다.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	for (UWidget* Widget = &Content; Widget != nullptr; Widget = Widget->GetParent())
	{
		Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void UELB_EatenListWidget::ToggleList()
{
	bOpen = !bOpen;
	ListBox->SetVisibility(bOpen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UELB_EatenListWidget::HandleToggle()
{
	ToggleList();
	UWidgetBlueprintLibrary::SetFocusToGameViewport();
}

void UELB_EatenListWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	if (GameMode == nullptr)
	{
		return;
	}

	// 9끼가 끝나면 결과 화면에 자리를 넘긴다. 위젯 자체를 감추면 Tick이 멈추므로 안쪽만 감춘다.
	WidgetTree->RootWidget->SetVisibility(GameMode->IsRunInProgress() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (GameMode->GetMealHistory().GetVersion() != ShownVersion)
	{
		ShownVersion = GameMode->GetMealHistory().GetVersion();
		RebuildList();
	}
}

UTextBlock* UELB_EatenListWidget::MakeText(const FText& Text, int32 Size, const FLinearColor& Color)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetText(Text);
	Label->SetColorAndOpacity(FSlateColor(Color));
	if (const AELB_HUD* Hud = GetHud())
	{
		Label->SetFont(Hud->GetFont(Size, true));
	}
	return Label;
}

void UELB_EatenListWidget::RebuildList()
{
	ListBox->ClearChildren();
	const AELB_GameMode* GameMode = GetHud()->GetGameMode();
	const TArray<FELB_MealHistory::FMeal>& Meals = GameMode->GetMealHistory().GetMeals();

	for (int32 Index = 0; Index < Meals.Num(); ++Index)
	{
		const FELB_MealHistory::FMeal& Meal = Meals[Index];
		if (!Meal.bFinished && Meal.FoodRowNames.IsEmpty())
		{
			break;
		}

		if (Index % MealsPerDay == 0)
		{
			UTextBlock* DayText = MakeText(FText::Format(UIText(TEXT("Eaten_Day")), FText::AsNumber(Index / MealsPerDay + 1)), 18, ELB_UITheme::GetOverlayTitleColor());
			if (UVerticalBoxSlot* DaySlot = Cast<UVerticalBoxSlot>(ListBox->AddChild(DayText)))
			{
				DaySlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 2.0f));
			}
		}

		auto AddToRow = [](UHorizontalBox& Row, UWidget* Widget, float RightPad)
		{
			if (UHorizontalBoxSlot* CellSlot = Cast<UHorizontalBoxSlot>(Row.AddChild(Widget)))
			{
				CellSlot->SetVerticalAlignment(VAlign_Center);
				CellSlot->SetPadding(FMargin(0.0f, 0.0f, RightPad, 0.0f));
			}
		};

		// 한 끼니에 최대 2개라 음식마다 한 줄씩 쓴다. 끼니 이름은 첫 줄에만 적는다.
		for (int32 FoodIndex = 0; FoodIndex < FMath::Max(1, Meal.FoodRowNames.Num()); ++FoodIndex)
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			USizeBox* MealBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			MealBox->SetWidthOverride(92.0f);
			MealBox->SetContent(MakeText(FoodIndex == 0 ? UIText(MealKeys[Index % MealsPerDay]) : FText::GetEmpty(), 15, ELB_UITheme::GetOverlayMutedColor()));
			AddToRow(*Row, MealBox, 8.0f);

			const FELB_FoodRow* Food = Meal.FoodRowNames.IsValidIndex(FoodIndex) ? GameMode->FindFood(Meal.FoodRowNames[FoodIndex]) : nullptr;
			if (Food != nullptr)
			{
				AddToRow(*Row, ELB_FoodVisuals::MakeImage(*WidgetTree, ELB_FoodVisuals::LoadFood(Meal.FoodRowNames[FoodIndex]), FVector2D(32.0f, 32.0f)), 8.0f);
				for (const EELB_CowCategory Category : Food->Tags)
				{
					AddToRow(*Row, ELB_FoodVisuals::MakeImage(*WidgetTree, ELB_FoodVisuals::LoadFlag(Category), FVector2D(27.0f, 18.0f)), 6.0f);
				}
				AddToRow(*Row, MakeText(Food->DisplayName, 16, ELB_UITheme::GetOverlayTextColor()), 0.0f);
			}
			else
			{
				AddToRow(*Row, MakeText(UIText(TEXT("Eaten_Skipped")), 16, ELB_UITheme::GetOverlayMutedColor()), 0.0f);
			}
			ListBox->AddChild(Row);
		}
	}

	if (!ListBox->HasAnyChildren())
	{
		ListBox->AddChild(MakeText(UIText(TEXT("Eaten_Empty")), 16, ELB_UITheme::GetOverlayMutedColor()));
	}
}
