#include "ELB_CowDexWidget.h"

#include "../ELB_AudioComponent.h"
#include "../ELB_GameMode.h"
#include "../ELB_SaveGame.h"
#include "../ELB_SaveSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "ELB_HUD.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"

namespace
{
	constexpr int32 DexColumns = 6;

	// 이름(???)과 힌트 글자 크기.
	constexpr int32 NameTextSize = 18;
	constexpr int32 HintTextSize = 17;

#if !UE_BUILD_SHIPPING
	// 확인용 도감 미리보기 상태: 0=저장 기록 그대로, 1=일부 발견(실루엣+컬러 비교), 2=전체 발견.
	int32 GDexPreviewMode = 0;

	FAutoConsoleCommandWithWorldAndArgs GPreviewDexCommand(
		TEXT("ELB.PreviewDex"),
		TEXT("확인용 도감 표시 전환(저장 파일 변경 없음). 예: ELB.PreviewDex Off | Sample | All"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic([](const TArray<FString>& Args, UWorld* World)
		{
			const FString Mode = Args.IsEmpty() ? TEXT("Sample") : Args[0];
			if (Mode.Equals(TEXT("All"), ESearchCase::IgnoreCase))
			{
				GDexPreviewMode = 2;
			}
			else if (Mode.Equals(TEXT("Sample"), ESearchCase::IgnoreCase))
			{
				GDexPreviewMode = 1;
			}
			else
			{
				GDexPreviewMode = 0;
			}

			if (World != nullptr)
			{
				if (const APlayerController* PC = World->GetFirstPlayerController())
				{
					if (AELB_HUD* Hud = PC->GetHUD<AELB_HUD>())
					{
						Hud->ShowCowDex();
					}
				}
			}
		}));
#endif

	// 도감 한 칸: 저장 키, 초상 아이콘 경로, 보여 줄 이름.
	struct FDexEntry
	{
		FName Key;
		FString IconPath;
		FText Name;
	};
}

void UELB_CowDexWidget::BuildContent(UVerticalBox& Content)
{
	const AELB_HUD* Hud = GetHud();
	const AELB_GameMode* GameMode = Hud != nullptr ? Hud->GetGameMode() : nullptr;
	const UELB_SaveSubsystem* SaveSubsystem = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UELB_SaveSubsystem>() : nullptr;

	TArray<FDexEntry> Entries;
	if (GameMode != nullptr)
	{
		for (const FELB_CowRow& Cow : GameMode->GetCowRows())
		{
			const FName CowKey = ELB_CowDex::GetCowKey(Cow.Category);
			const FString AssetName = FString::Printf(TEXT("T_ELB_Dex_%s"), *CowKey.ToString());
			Entries.Add({ CowKey, FString::Printf(TEXT("/Game/UI/%s.%s"), *AssetName, *AssetName),
				FText::Format(UIText(TEXT("CowWithCountry")), Cow.CowName, Cow.Country) });
		}
	}
	Entries.Add({ TEXT("Hybrid"), TEXT("/Game/UI/T_ELB_Dex_Hybrid.T_ELB_Dex_Hybrid"), UIText(TEXT("Dex_Hybrid")) });
	Entries.Add({ TEXT("Golden"), TEXT("/Game/UI/T_ELB_Dex_Golden.T_ELB_Dex_Golden"), UIText(TEXT("Dex_Golden")) });
	Entries.Add({ TEXT("HalfCow"), TEXT("/Game/UI/T_ELB_Dex_HalfCow.T_ELB_Dex_HalfCow"), UIText(TEXT("Result_HalfCow")) });
	Entries.Add({ TEXT("Human"), TEXT("/Game/UI/T_ELB_Dex_Human.T_ELB_Dex_Human"), UIText(TEXT("Result_Human")) });

	auto IsEntryFound = [&](int32 Index, const FDexEntry& Entry) -> bool
	{
#if !UE_BUILD_SHIPPING
		if (GDexPreviewMode == 2)
		{
			return true;
		}
		if (GDexPreviewMode == 1)
		{
			return Index == 0 || Index == 1 || Index == 4 || Index == 9 || Index == 10;
		}
#endif
		return SaveSubsystem != nullptr && SaveSubsystem->IsDiscovered(Entry.Key);
	};

	int32 FoundCount = 0;
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		FoundCount += IsEntryFound(Index, Entries[Index]) ? 1 : 0;
	}

	AddText(Content, UIText(TEXT("Dex_Title")), ELB_UITheme::ScreenTitleSize, true);
	UTextBlock* CountText = AddText(Content, FText::Format(UIText(TEXT("Dex_Count")), FText::AsNumber(FoundCount), FText::AsNumber(Entries.Num())),
		ELB_UITheme::BodySize, true);
	CountText->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	AddText(Content, UIText(TEXT("Dex_HintGuide")), ELB_UITheme::CaptionSize)->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkSecondary()));

	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("DexGrid"));
	Grid->SetSlotPadding(FMargin(7.0f, 6.0f));
	if (UVerticalBoxSlot* GridSlot = Cast<UVerticalBoxSlot>(Content.AddChild(Grid)))
	{
		GridSlot->SetPadding(FMargin(0.0f, 8.0f));
		GridSlot->SetHorizontalAlignment(HAlign_Center);
	}

	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		const FDexEntry& Entry = Entries[Index];
		const bool bFound = IsEntryFound(Index, Entry);

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(262.0f);
		// 네 줄까지 가는 힌트도 들어가게 높이를 고정한다. 줄바꿈에 따라 바뀌면 화면 맞춤 배율과 서로 밀 수 있다.
		CardSize->SetHeightOverride(216.0f);

		UBorder* CardBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		CardBorder->SetBrush(bFound ? ELB_UITheme::GetDexFoundCardBrush() : ELB_UITheme::GetDexLockedCardBrush());
		CardBorder->SetPadding(FMargin(8.0f, 7.0f));

		UVerticalBox* CardBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

		// 상단 초상/실루엣 아이콘. 틴트는 원본 색에 곱해지므로, 못 만난 항목은 RGB를 0으로 두어야 무늬·색 없이 알파 윤곽만 남는다.
		USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		IconSize->SetWidthOverride(78.0f);
		IconSize->SetHeightOverride(78.0f);
		UImage* IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* IconTex = LoadObject<UTexture2D>(nullptr, *Entry.IconPath))
		{
			IconImage->SetBrushFromTexture(IconTex, false);
		}
		IconImage->SetColorAndOpacity(bFound ? FLinearColor::White : FLinearColor(0.0f, 0.0f, 0.0f, 0.90f));
		IconSize->SetContent(IconImage);
		if (UVerticalBoxSlot* IconSlot = Cast<UVerticalBoxSlot>(CardBox->AddChild(IconSize)))
		{
			IconSlot->SetHorizontalAlignment(HAlign_Center);
			IconSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
		}

		// 중단 이름(못 만난 항목은 ???)
		UTextBlock* NameBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		NameBlock->SetText(bFound ? Entry.Name : UIText(TEXT("Dex_Unknown")));
		NameBlock->SetJustification(ETextJustify::Center);
		NameBlock->SetWrapTextAt(240.0f);
		NameBlock->SetColorAndOpacity(FSlateColor(bFound ? ELB_UITheme::GetInkPrimary() : ELB_UITheme::GetInkSecondary()));
		if (Hud != nullptr)
		{
			NameBlock->SetFont(Hud->GetFont(NameTextSize, true));
		}
		if (UVerticalBoxSlot* NameSlot = Cast<UVerticalBoxSlot>(CardBox->AddChild(NameBlock)))
		{
			NameSlot->SetHorizontalAlignment(HAlign_Center);
		}

		if (!bFound)
		{
			CardBorder->SetCursor(EMouseCursor::Hand);
			LockedCards.Add(CardBorder);
			LockedTexts.Add(NameBlock);
			LockedKeys.Add(Entry.Key);
		}

		CardBorder->SetContent(CardBox);
		CardSize->SetContent(CardBorder);

		if (UUniformGridSlot* Cell = Grid->AddChildToUniformGrid(CardSize, Index / DexColumns, Index % DexColumns))
		{
			Cell->SetHorizontalAlignment(HAlign_Center);
			Cell->SetVerticalAlignment(VAlign_Fill);
		}
	}

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("Dex_ToFoods")), GET_FUNCTION_NAME_CHECKED(UELB_CowDexWidget, HandleFoodDex),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Primary, 200.0f);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_CowDexWidget, HandleBack),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 180.0f);
}

FReply UELB_CowDexWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	for (int32 Index = 0; Index < LockedCards.Num(); ++Index)
	{
		if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !LockedCards[Index]->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
		{
			continue;
		}

		const bool bShowHint = !HintedIndices.Contains(Index);
		if (bShowHint)
		{
			HintedIndices.Add(Index);
		}
		else
		{
			HintedIndices.Remove(Index);
		}
		LockedTexts[Index]->SetText(bShowHint ? UIText(*FString::Printf(TEXT("Hint_%s"), *LockedKeys[Index].ToString())) : UIText(TEXT("Dex_Unknown")));

		LockedTexts[Index]->SetColorAndOpacity(FSlateColor(bShowHint ? ELB_UITheme::GetInkPrimary() : ELB_UITheme::GetInkSecondary()));

		const AELB_HUD* Hud = GetHud();
		if (Hud != nullptr)
		{
			LockedTexts[Index]->SetFont(Hud->GetFont(bShowHint ? HintTextSize : NameTextSize, true));
			const AELB_GameMode* GameMode = Hud->GetGameMode();
			if (GameMode != nullptr && GameMode->GetAudioComponent() != nullptr)
			{
				GameMode->GetAudioComponent()->PlayButtonClickSound();
			}
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UELB_CowDexWidget::HandleFoodDex()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowFoodDex();
	}
}

void UELB_CowDexWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}
