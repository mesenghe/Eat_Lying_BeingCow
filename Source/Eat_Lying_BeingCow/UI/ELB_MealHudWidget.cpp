#include "ELB_MealHudWidget.h"

#include "../ELB_GameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"

namespace
{
	// 식탁 자리 수보다 넉넉하게 만들어 두는 음식 줄 수. 남는 줄은 숨긴다.
	constexpr int32 MaxFoodLines = 4;

	const TCHAR* const MealNameKeys[] = { TEXT("Hud_Breakfast"), TEXT("Hud_Lunch"), TEXT("Hud_Dinner") };
	const TCHAR* const PartKeys[] = { TEXT("Part_Ears"), TEXT("Part_Tail"), TEXT("Part_Horns"), TEXT("Part_Nose") };

	// 지금 배율 구간을 색으로 보여 준다: 즉시 초록, 1.5 노랑, 1.0 주황, 버팀 빨강.
	FLinearColor GetGaugeColor(float Multiplier)
	{
		if (Multiplier >= 2.0f)
		{
			return FLinearColor(0.3f, 0.9f, 0.35f);
		}
		if (Multiplier >= 1.5f)
		{
			return FLinearColor(1.0f, 0.85f, 0.2f);
		}
		if (Multiplier >= 1.0f)
		{
			return FLinearColor(1.0f, 0.5f, 0.15f);
		}
		return FLinearColor(0.9f, 0.2f, 0.2f);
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
	MealText = AddText(Content, FText::GetEmpty(), 26, true);
	StatusText = AddText(Content, FText::GetEmpty(), 22);

	USizeBox* GaugeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	GaugeBox->SetWidthOverride(360.0f);
	GaugeBox->SetHeightOverride(14.0f);
	Gauge = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	GaugeBox->SetContent(Gauge);
	if (UVerticalBoxSlot* GaugeSlot = Cast<UVerticalBoxSlot>(Content.AddChild(GaugeBox)))
	{
		GaugeSlot->SetPadding(FMargin(0.0f, 4.0f));
	}

	for (int32 Index = 0; Index < MaxFoodLines; ++Index)
	{
		FoodTexts.Add(AddText(Content, FText::GetEmpty(), 22));
	}
	PartsText = AddText(Content, FText::GetEmpty(), 20);
}

FText UELB_MealHudWidget::GetShapeText(const FString& ShapeName)
{
	const FString Key = TEXT("Shape_") + ShapeName;
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(TEXT("ST_UI"));
	return Table.IsValid() && Table->FindEntry(Key).IsValid() ? FText::FromStringTable(TEXT("ST_UI"), Key) : FText::FromString(ShapeName);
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
		StatusText->SetText(FText::Format(UIText(TEXT("Hud_PickFoods")), FText::AsNumber(State.EatenCount), FText::AsNumber(State.FoodsPerMeal), SecondsLeft));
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

	// 게이지는 식후 단계에만 보인다. 남은 시간만큼 차 있고, 색은 지금 누우면 받는 배율 구간이다.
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
			FoodTexts[Index]->SetText(FText::Format(UIText(Food.bEaten ? TEXT("Hud_FoodEaten") : TEXT("Hud_Food")), GetShapeText(Food.ShapeName), Food.Name));
			FoodTexts[Index]->SetColorAndOpacity(FSlateColor(Food.bEaten ? FLinearColor(0.55f, 0.55f, 0.55f) : FLinearColor::White));
		}
	}

	TArray<FText> PartNames;
	for (int32 PartIndex = 0; PartIndex < FMath::Min(State.CowPartStage, static_cast<int32>(UE_ARRAY_COUNT(PartKeys))); ++PartIndex)
	{
		PartNames.Add(UIText(PartKeys[PartIndex]));
	}
	PartsText->SetText(FText::Format(UIText(TEXT("Hud_CowParts")), PartNames.IsEmpty() ? UIText(TEXT("Hud_None")) : FText::Join(FText::FromString(TEXT(", ")), PartNames)));
}
