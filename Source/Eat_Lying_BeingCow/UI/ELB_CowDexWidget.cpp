#include "ELB_CowDexWidget.h"

#include "../ELB_GameMode.h"
#include "../ELB_SaveGame.h"
#include "../ELB_SaveSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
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
	constexpr int32 DexColumns = 4;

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

	// 도감 한 칸: 저장 키, 초상 아이콘 경로, 보여 줄 이름, 순도를 보여 줄지.
	struct FDexEntry
	{
		FName Key;
		FString IconPath;
		FText Name;
		bool bShowPurity = true;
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
				FText::Format(UIText(TEXT("CowWithCountry")), Cow.CowName, Cow.Country), true });
		}
	}
	Entries.Add({ TEXT("Hybrid"), TEXT("/Game/UI/T_ELB_Dex_Hybrid.T_ELB_Dex_Hybrid"), UIText(TEXT("Dex_Hybrid")), true });
	Entries.Add({ TEXT("Golden"), TEXT("/Game/UI/T_ELB_Dex_Golden.T_ELB_Dex_Golden"), UIText(TEXT("Dex_Golden")), true });
	Entries.Add({ TEXT("HalfCow"), TEXT("/Game/UI/T_ELB_Dex_HalfCow.T_ELB_Dex_HalfCow"), UIText(TEXT("Result_HalfCow")), false });
	Entries.Add({ TEXT("Human"), TEXT("/Game/UI/T_ELB_Dex_Human.T_ELB_Dex_Human"), UIText(TEXT("Result_Human")), false });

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

	auto GetEntryPurity = [&](int32 Index, const FDexEntry& Entry) -> int32
	{
#if !UE_BUILD_SHIPPING
		if (GDexPreviewMode > 0 && (SaveSubsystem == nullptr || !SaveSubsystem->IsDiscovered(Entry.Key)))
		{
			return 72 + (Index * 5) % 27;
		}
#endif
		return SaveSubsystem != nullptr ? FMath::RoundToInt(SaveSubsystem->GetBestPurity(Entry.Key)) : 0;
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
		CardSize->SetWidthOverride(228.0f);
		// 두 줄 품종명과 순도까지 셀의 원하는 높이에 반영한다.
		CardSize->SetMinDesiredHeight(154.0f);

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
		NameBlock->SetWrapTextAt(208.0f);
		NameBlock->SetColorAndOpacity(FSlateColor(bFound ? ELB_UITheme::GetInkPrimary() : ELB_UITheme::GetInkSecondary()));
		if (Hud != nullptr)
		{
			NameBlock->SetFont(Hud->GetFont(16, true));
		}
		if (UVerticalBoxSlot* NameSlot = Cast<UVerticalBoxSlot>(CardBox->AddChild(NameBlock)))
		{
			NameSlot->SetHorizontalAlignment(HAlign_Center);
		}

		// 하단 최고 순도 표시(순도가 있는 발견 항목만)
		if (bFound && Entry.bShowPurity)
		{
			UTextBlock* PurityBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			PurityBlock->SetText(FText::Format(UIText(TEXT("Result_Purity")), FText::AsNumber(GetEntryPurity(Index, Entry))));
			PurityBlock->SetJustification(ETextJustify::Center);
			PurityBlock->SetColorAndOpacity(FSlateColor(ELB_UITheme::GetInkAccent()));
			if (Hud != nullptr)
			{
				PurityBlock->SetFont(Hud->GetFont(14, true));
			}
			if (UVerticalBoxSlot* PuritySlot = Cast<UVerticalBoxSlot>(CardBox->AddChild(PurityBlock)))
			{
				PuritySlot->SetHorizontalAlignment(HAlign_Center);
				PuritySlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
			}
		}

		CardBorder->SetContent(CardBox);
		CardSize->SetContent(CardBorder);

		if (UUniformGridSlot* Cell = Grid->AddChildToUniformGrid(CardSize, Index / DexColumns, Index % DexColumns))
		{
			Cell->SetHorizontalAlignment(HAlign_Center);
			Cell->SetVerticalAlignment(VAlign_Fill);
		}
	}

	AddButton(Content, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_CowDexWidget, HandleBack),
		ELB_UITheme::ButtonTextSize, EELB_ButtonTone::Secondary, 180.0f);
}

void UELB_CowDexWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}
