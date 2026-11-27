#include "ELB_CowDexWidget.h"

#include "../ELB_GameMode.h"
#include "../ELB_SaveGame.h"
#include "../ELB_SaveSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"
#include "Engine/GameInstance.h"

namespace
{
	// 도감 한 칸: 저장 키, 보여 줄 이름, 순도를 보여 줄지.
	struct FDexEntry
	{
		FName Key;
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
			Entries.Add({ ELB_CowDex::GetCowKey(Cow.Category), FText::Format(UIText(TEXT("CowWithCountry")), Cow.CowName, Cow.Country), true });
		}
	}
	Entries.Add({ TEXT("Hybrid"), UIText(TEXT("Dex_Hybrid")), true });
	Entries.Add({ TEXT("Golden"), UIText(TEXT("Dex_Golden")), true });
	Entries.Add({ TEXT("HalfCow"), UIText(TEXT("Result_HalfCow")), false });
	Entries.Add({ TEXT("Human"), UIText(TEXT("Result_Human")), false });

	int32 FoundCount = 0;
	for (const FDexEntry& Entry : Entries)
	{
		FoundCount += SaveSubsystem != nullptr && SaveSubsystem->IsDiscovered(Entry.Key) ? 1 : 0;
	}

	AddText(Content, UIText(TEXT("Dex_Title")), 44, true);
	AddText(Content, FText::Format(UIText(TEXT("Dex_Count")), FText::AsNumber(FoundCount), FText::AsNumber(Entries.Num())), 24);

	for (const FDexEntry& Entry : Entries)
	{
		const bool bFound = SaveSubsystem != nullptr && SaveSubsystem->IsDiscovered(Entry.Key);
		FText Line = UIText(TEXT("Dex_Unknown"));
		if (bFound)
		{
			Line = Entry.bShowPurity
				? FText::Format(UIText(TEXT("Dex_Found")), Entry.Name, FText::AsNumber(FMath::RoundToInt(SaveSubsystem->GetBestPurity(Entry.Key))))
				: Entry.Name;
		}
		UTextBlock* Text = AddText(Content, Line, 22);
		Text->SetColorAndOpacity(FSlateColor(bFound ? FLinearColor::White : FLinearColor(0.45f, 0.45f, 0.45f)));
	}

	AddButton(Content, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_CowDexWidget, HandleBack));
}

void UELB_CowDexWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTitle();
	}
}
