#include "ELB_MealHudWidget.h"

#include "../ELB_GameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"

namespace
{
	// 식탁 자리 수보다 넉넉하게 만들어 두는 음식 줄 수. 남는 줄은 숨긴다.
	constexpr int32 MaxFoodLines = 4;

	const TCHAR* const MealNameKeys[] = { TEXT("Hud_Breakfast"), TEXT("Hud_Lunch"), TEXT("Hud_Dinner") };
	const TCHAR* const PartKeys[] = { TEXT("Part_Ears"), TEXT("Part_Tail"), TEXT("Part_Horns"), TEXT("Part_Nose") };

	// 지금 배율 구간을 색으로 보여 준다: 즉시 초록, 1.5 노랑, 0.5 주황, 버팀 빨강.
	FLinearColor GetGaugeColor(float Multiplier)
	{
		if (Multiplier >= 2.0f)
		{
			return FLinearColor(0.32f, 0.92f, 0.40f);
		}
		if (Multiplier >= 1.5f)
		{
			return FLinearColor(1.0f, 0.84f, 0.22f);
		}
		if (Multiplier > 0.0f)
		{
			return FLinearColor(1.0f, 0.52f, 0.18f);
		}
		return FLinearColor(0.92f, 0.24f, 0.22f);
	}

	FText FormatMultiplier(float Multiplier)
	{
		FNumberFormattingOptions Options;
		Options.MinimumFractionalDigits = 1;
		Options.MaximumFractionalDigits = 1;
		return FText::AsNumber(Multiplier, &Options);
	}
}

void UELB_MealHudWidget::BuildContent(UVerticalBox& Content)
{
	MealText = AddText(Content, FText::GetEmpty(), ELB_UITheme::EmphasisSize, true);
	MealText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetOverlayTitleColor()));

	StatusText = AddText(Content, FText::GetEmpty(), 18, true);

	USizeBox* GaugeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	GaugeBox->SetHeightOverride(13.0f);
	Gauge = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Gauge->SetWidgetStyle(ELB_UITheme::GetGaugeStyle());
	GaugeBox->SetContent(Gauge);
	if (UVerticalBoxSlot* GaugeSlot = Cast<UVerticalBoxSlot>(Content.AddChild(GaugeBox)))
	{
		GaugeSlot->SetPadding(FMargin(0.0f, 4.0f));
		GaugeSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	for (int32 Index = 0; Index < MaxFoodLines; ++Index)
	{
		FoodTexts.Add(AddText(Content, FText::GetEmpty(), 19, false));
	}

	PartsText = AddText(Content, FText::GetEmpty(), 18, true);
	PartsText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetOverlayAccentColor()));

	HoverHintText = AddText(Content, UIText(TEXT("Hud_HoverHint")), ELB_UITheme::CaptionSize);
	HoverHintText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetOverlayMutedColor()));
}

void UELB_MealHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	if (GameMode == nullptr)
	{
		return;
	}

	using EPhase = FELB_MealHudState::EPhase;
	const FELB_MealHudState State = GameMode->GetMealHudState();

	// 9끼가 끝나면 결과 표시에 자리를 넘긴다.
	const bool bPlaying = State.Phase != EPhase::NotStarted && State.Phase != EPhase::Finished;
	SetVisibility(bPlaying ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bPlaying)
	{
		return;
	}

	MealText->SetText(FText::Format(UIText(TEXT("Hud_DayMeal")),
		FText::AsNumber(State.MealIndex / State.MealsPerDay + 1), UIText(MealNameKeys[State.MealIndex % State.MealsPerDay]),
		FText::AsNumber(State.MealIndex + 1), FText::AsNumber(State.MealCount)));

	const FText SecondsLeft = FText::AsNumber(FMath::CeilToInt(State.SecondsLeft));
	switch (State.Phase)
	{
	case EPhase::Table:
		StatusText->SetText(FText::Format(UIText(TEXT("Hud_PickFoods")), FText::AsNumber(State.PickedCount), FText::AsNumber(State.FoodsPerMeal)));
		break;
	case EPhase::Eating:
		StatusText->SetText(UIText(TEXT("Hud_Eating")));
		break;
	case EPhase::AfterMeal:
		StatusText->SetText(FText::Format(UIText(TEXT("Hud_LieDown")), FormatMultiplier(State.CurrentMultiplier), SecondsLeft));
		break;
	case EPhase::Lying:
		StatusText->SetText(UIText(TEXT("Hud_Lying")));
		break;
	case EPhase::NotStarted:
	case EPhase::Finished:
		break;
	}

	// 식후에만 게이지를 표시한다. 카드 너비는 문구와 게이지 표시 여부에 관계없이 일정하다.
	const bool bShowGauge = State.Phase == EPhase::AfterMeal;
	Gauge->GetParent()->SetVisibility(bShowGauge ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bShowGauge)
	{
		Gauge->SetPercent(State.TimeFraction);
		Gauge->SetFillColorAndOpacity(GetGaugeColor(State.CurrentMultiplier));
	}

	for (int32 Index = 0; Index < FoodTexts.Num(); ++Index)
	{
		const bool bHasFood = State.Foods.IsValidIndex(Index);
		FoodTexts[Index]->SetVisibility(bHasFood ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bHasFood)
		{
			const FELB_MealHudState::FFood& Food = State.Foods[Index];
			const TCHAR* FoodKey = Food.bEaten ? TEXT("Hud_FoodEaten") : Food.bPicked ? TEXT("Hud_FoodPicked") : TEXT("Hud_Food");
			const FLinearColor FoodColor = Food.bEaten ? ELB_UITheme::GetOverlayMutedColor()
				: Food.bPicked ? ELB_UITheme::GetOverlayAccentColor() : ELB_UITheme::GetOverlayTextColor();
			FoodTexts[Index]->SetText(FText::Format(UIText(FoodKey), FText::AsNumber(Food.SlotNumber), Food.Name));
			FoodTexts[Index]->SetColorAndOpacity(FSlateColor(FoodColor));
		}
	}

	HoverHintText->SetVisibility(State.Phase == EPhase::Table ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	TArray<FText> PartNames;
	for (int32 PartIndex = 0; PartIndex < FMath::Min(State.CowPartStage, static_cast<int32>(UE_ARRAY_COUNT(PartKeys))); ++PartIndex)
	{
		PartNames.Add(UIText(PartKeys[PartIndex]));
	}
	PartsText->SetText(FText::Format(UIText(TEXT("Hud_CowParts")), PartNames.IsEmpty() ? UIText(TEXT("Hud_None")) : FText::Join(FText::FromString(TEXT(", ")), PartNames)));
}
