#include "ELB_HUD.h"

#include "../ELB_GameMode.h"
#include "../ELB_SaveSubsystem.h"
#include "ELB_FortuneWidget.h"
#include "ELB_MealHudWidget.h"
#include "ELB_ProfileWidget.h"
#include "ELB_SettingsWidget.h"
#include "ELB_TargetSelectWidget.h"
#include "ELB_TitleWidget.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

void AELB_HUD::BeginPlay()
{
	Super::BeginPlay();

	LastProfile = FELB_PlayerProfile();
	ShowTitle();

	QuickStartCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.QuickStart"),
		TEXT("화면을 건너뛰고 게임 모드의 Temporary Profile로 바로 판을 시작한다(확인용)."),
		FConsoleCommandDelegate::CreateUObject(this, &AELB_HUD::QuickStart));
	ScreenCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.Screen"),
		TEXT("확인용으로 화면을 바로 연다. 예: ELB.Screen Profile (Title, Settings, Profile, Fortune, Target)"),
		FConsoleCommandWithArgsDelegate::CreateUObject(this, &AELB_HUD::HandleScreenCommand));
}

void AELB_HUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (IConsoleObject** Command : { &QuickStartCommand, &ScreenCommand })
	{
		if (*Command != nullptr)
		{
			IConsoleManager::Get().UnregisterConsoleObject(*Command);
			*Command = nullptr;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AELB_HUD::HandleScreenCommand(const TArray<FString>& Args)
{
	const FString Screen = Args.IsEmpty() ? FString() : Args[0];
	if (Screen == TEXT("Title"))
	{
		ShowTitle();
	}
	else if (Screen == TEXT("Settings"))
	{
		ShowSettings();
	}
	else if (Screen == TEXT("Profile"))
	{
		ShowProfile();
	}
	else if (Screen == TEXT("Fortune"))
	{
		ShowFortune(LastProfile);
	}
	else if (Screen == TEXT("Target"))
	{
		ShowTargetSelect(LastProfile);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ELB_HUD: 사용법: ELB.Screen Title|Settings|Profile|Fortune|Target"));
	}
}

AELB_GameMode* AELB_HUD::GetGameMode() const
{
	return GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<AELB_GameMode>() : nullptr;
}

void AELB_HUD::ShowTitle()
{
	ReplaceScreen(EScreen::Title, UELB_MenuWidgetBase::Create<UELB_TitleWidget>(*this));
}

void AELB_HUD::ShowSettings()
{
	ReplaceScreen(EScreen::Settings, UELB_MenuWidgetBase::Create<UELB_SettingsWidget>(*this));
}

void AELB_HUD::ShowProfile()
{
	ReplaceScreen(EScreen::Profile, UELB_MenuWidgetBase::Create<UELB_ProfileWidget>(*this));
}

void AELB_HUD::ShowFortune(const FELB_PlayerProfile& Profile)
{
	FELB_ProfileResult Result;
	const AELB_GameMode* GameMode = GetGameMode();
	if (GameMode == nullptr || !GameMode->EvaluateProfile(Profile, Result))
	{
		UE_LOG(LogTemp, Warning, TEXT("ELB_HUD: 프로필을 계산할 수 없어 운세 화면을 열지 않습니다."));
		return;
	}

	LastProfile = Profile;
	UELB_FortuneWidget* Widget = UELB_MenuWidgetBase::Create<UELB_FortuneWidget>(*this, [&](UELB_FortuneWidget& NewWidget)
	{
		NewWidget.SetFortune(Profile, Result);
	});
	ReplaceScreen(EScreen::Fortune, Widget);
}

void AELB_HUD::ShowTargetSelect(const FELB_PlayerProfile& Profile)
{
	LastProfile = Profile;
	UELB_TargetSelectWidget* Widget = UELB_MenuWidgetBase::Create<UELB_TargetSelectWidget>(*this, [&](UELB_TargetSelectWidget& NewWidget)
	{
		NewWidget.SetProfile(Profile);
	});
	ReplaceScreen(EScreen::TargetSelect, Widget);
}

void AELB_HUD::StartRun(const FELB_PlayerProfile& Profile, EELB_CowCategory TargetCategory)
{
	AELB_GameMode* GameMode = GetGameMode();
	if (GameMode == nullptr)
	{
		return;
	}

	LastProfile = Profile;
	ReplaceScreen(EScreen::None, nullptr);
	if (!GameMode->StartRun(Profile, TargetCategory))
	{
		ShowTitle();
		return;
	}

	if (MealHudWidget == nullptr)
	{
		MealHudWidget = UELB_MenuWidgetBase::Create<UELB_MealHudWidget>(*this);
		MealHudWidget->AddToViewport();
	}
}

// 문구 테이블의 FText는 언어가 바뀌면 다시 풀리지만, 위젯을 다시 만들어 크기와 줄바꿈까지 새 언어에 맞춘다.
void AELB_HUD::ChangeLanguage(EELB_Language NewLanguage)
{
	if (UELB_SaveSubsystem* SaveSubsystem = GetGameInstance()->GetSubsystem<UELB_SaveSubsystem>())
	{
		SaveSubsystem->SetLanguage(NewLanguage);
	}

	switch (CurrentScreen)
	{
	case EScreen::Title:
		ShowTitle();
		break;
	case EScreen::Settings:
		ShowSettings();
		break;
	case EScreen::Profile:
		ShowProfile();
		break;
	case EScreen::Fortune:
		ShowFortune(LastProfile);
		break;
	case EScreen::TargetSelect:
		ShowTargetSelect(LastProfile);
		break;
	case EScreen::None:
		break;
	}
}

// 글꼴 면이 지정되어 있으면 굵기 이름(Regular, Bold)으로 묶은 글꼴을 만든다. 글꼴 면은 게임 모드 Class Defaults가 붙잡고 있어 사라지지 않는다.
FSlateFontInfo AELB_HUD::GetFont(int32 Size, bool bBold) const
{
	const AELB_GameMode* GameMode = GetGameMode();
	const UFontFace* Regular = GameMode != nullptr ? GameMode->GetUIRegularFontFace() : nullptr;
	const UFontFace* Bold = GameMode != nullptr ? GameMode->GetUIBoldFontFace() : nullptr;

	if (Regular == nullptr)
	{
		FSlateFontInfo Fallback = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		return Fallback;
	}

	if (!CompositeFont.IsValid())
	{
		TSharedRef<FStandaloneCompositeFont> NewFont = MakeShared<FStandaloneCompositeFont>();
		FTypefaceEntry& RegularEntry = NewFont->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Regular"));
		RegularEntry.Font = FFontData(Regular);
		FTypefaceEntry& BoldEntry = NewFont->DefaultTypeface.Fonts.Emplace_GetRef(TEXT("Bold"));
		BoldEntry.Font = FFontData(Bold != nullptr ? Bold : Regular);
		CompositeFont = NewFont;
	}

	return FSlateFontInfo(CompositeFont, Size, bBold ? TEXT("Bold") : TEXT("Regular"));
}

void AELB_HUD::ReplaceScreen(EScreen NewScreen, UELB_MenuWidgetBase* NewWidget)
{
	if (CurrentWidget != nullptr)
	{
		CurrentWidget->RemoveFromParent();
	}

	static const TCHAR* const ScreenNames[] = { TEXT("없음(플레이)"), TEXT("타이틀"), TEXT("설정"), TEXT("프로필"), TEXT("운세"), TEXT("목표 소") };
	UE_LOG(LogTemp, Log, TEXT("ELB_HUD: 화면 전환: %s"), ScreenNames[static_cast<int32>(NewScreen)]);

	CurrentScreen = NewScreen;
	CurrentWidget = NewWidget;
	if (CurrentWidget != nullptr)
	{
		CurrentWidget->AddToViewport();
	}
}

void AELB_HUD::QuickStart()
{
	if (const AELB_GameMode* GameMode = GetGameMode())
	{
		UE_LOG(LogTemp, Log, TEXT("ELB_HUD: ELB.QuickStart - 임시 프로필로 바로 시작합니다."));
		StartRun(GameMode->GetTemporaryProfile(), GameMode->GetTemporaryTargetCategory());
	}
}
