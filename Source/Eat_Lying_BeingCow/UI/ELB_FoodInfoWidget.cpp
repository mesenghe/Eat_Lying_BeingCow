#include "ELB_FoodInfoWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"
#include "ELB_UITheme.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// 그림은 Content/UI에 있고, 패키지에는 이 폴더를 통째로 넣는다(DefaultGame.ini).
	UTexture2D* LoadUITexture(const FString& AssetName)
	{
		return LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/UI/%s.%s"), *AssetName, *AssetName));
	}

	FString GetCategoryKey(EELB_CowCategory Category)
	{
		return StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
	}
}

UTexture2D* ELB_FoodVisuals::LoadFlag(EELB_CowCategory Category)
{
	return LoadUITexture(TEXT("T_ELB_Flag_") + GetCategoryKey(Category));
}

UTexture2D* ELB_FoodVisuals::LoadFood(FName FoodRowName)
{
	return LoadUITexture(TEXT("T_ELB_Food_") + FoodRowName.ToString());
}

FText ELB_FoodVisuals::GetCountryName(EELB_CowCategory Category)
{
	return FText::FromStringTable(TEXT("ST_Cows"), TEXT("Country_") + GetCategoryKey(Category));
}

UImage* ELB_FoodVisuals::MakeImage(UWidgetTree& Tree, UTexture2D* Texture, const FVector2D& Size)
{
	UImage* Image = Tree.ConstructWidget<UImage>(UImage::StaticClass());
	if (Texture != nullptr)
	{
		// 화면에 붙기 전에는 SetDesiredSizeOverride가 듣지 않으므로 브러시에 크기를 적는다.
		FSlateBrush Brush;
		Brush.SetResourceObject(Texture);
		Brush.ImageSize = Size;
		Image->SetBrush(Brush);
	}
	return Image;
}

UELB_FoodInfoWidget* UELB_FoodInfoWidget::Create(AELB_HUD& Hud)
{
	UELB_FoodInfoWidget* Widget = CreateWidget<UELB_FoodInfoWidget>(Hud.GetOwningPlayerController(), UELB_FoodInfoWidget::StaticClass());
	if (Widget == nullptr)
	{
		return nullptr;
	}

	Widget->OwnerHud = &Hud;
	if (Widget->WidgetTree == nullptr)
	{
		Widget->WidgetTree = NewObject<UWidgetTree>(Widget, TEXT("WidgetTree"), RF_Transient);
	}
	UBorder* Card = Widget->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrush(ELB_UITheme::GetCornerHudBrush());
	Card->SetPadding(FMargin(16.0f, 10.0f));
	Widget->Content = Widget->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Widget->Content);
	Widget->WidgetTree->RootWidget = Card;
	Widget->SetVisibility(ESlateVisibility::Collapsed);
	return Widget;
}

void UELB_FoodInfoWidget::ShowFood(FName FoodRowName, const FELB_FoodRow& Food, const FVector2D& MousePosition, const FVector2D& ViewportSize)
{
	if (ShownRowName != FoodRowName)
	{
		ShownRowName = FoodRowName;
		Content->ClearChildren();

		auto AddLabel = [this](UPanelWidget& Parent, const FText& Text, int32 Size, const FLinearColor& Color)
		{
			UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Label->SetText(Text);
			Label->SetColorAndOpacity(FSlateColor(Color));
			if (const AELB_HUD* Hud = OwnerHud.Get())
			{
				Label->SetFont(Hud->GetFont(Size, true));
			}
			return Parent.AddChild(Label);
		};

		AddLabel(*Content, Food.DisplayName, 24, ELB_UITheme::GetOverlayTitleColor());
		for (const EELB_CowCategory Category : Food.Tags)
		{
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			if (UHorizontalBoxSlot* FlagSlot = Cast<UHorizontalBoxSlot>(Row->AddChild(
				ELB_FoodVisuals::MakeImage(*WidgetTree, ELB_FoodVisuals::LoadFlag(Category), FVector2D(60.0f, 40.0f)))))
			{
				FlagSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
				FlagSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UHorizontalBoxSlot* NameSlot = Cast<UHorizontalBoxSlot>(AddLabel(*Row, ELB_FoodVisuals::GetCountryName(Category), 20, ELB_UITheme::GetOverlayTextColor())))
			{
				NameSlot->SetVerticalAlignment(VAlign_Center);
			}
			if (UVerticalBoxSlot* RowSlot = Cast<UVerticalBoxSlot>(Content->AddChild(Row)))
			{
				RowSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
			}
		}
	}

	// 식탁 옆 버튼을 덮지 않게 커서 위로 펼친다. 화면 오른쪽·위쪽에서는 반대로 펼쳐 잘리지 않게 한다.
	const FVector2D Alignment(MousePosition.X > ViewportSize.X * 0.7f ? 1.0 : 0.0, MousePosition.Y < ViewportSize.Y * 0.2f ? 0.0 : 1.0);
	const FVector2D Offset(Alignment.X > 0.5 ? -18.0 : 22.0, Alignment.Y > 0.5 ? -14.0 : 22.0);
	SetAlignmentInViewport(Alignment);
	SetPositionInViewport(MousePosition + Offset, true);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UELB_FoodInfoWidget::HideFood()
{
	ShownRowName = NAME_None;
	SetVisibility(ESlateVisibility::Collapsed);
}
