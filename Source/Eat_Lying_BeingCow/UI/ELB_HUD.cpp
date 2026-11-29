#include "ELB_HUD.h"

#include "../ELB_GameMode.h"
#include "../ELB_SaveSubsystem.h"
#include "../ELB_TransformComponent.h"
#include "ELB_CowDexWidget.h"
#include "ELB_EatenListWidget.h"
#include "ELB_FoodDexWidget.h"
#include "ELB_FortuneWidget.h"
#include "ELB_MealHudWidget.h"
#include "ELB_PreviewBannerWidget.h"
#include "ELB_ProfileWidget.h"
#include "ELB_ResultCardWidget.h"
#include "ELB_SettingsWidget.h"
#include "ELB_TitleWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace
{
	// 확인용 설정: 1이면 결과 카드가 뜬 뒤 게임 화면 스크린샷을 Saved/Screenshots에 남긴다.
	TAutoConsoleVariable<int32> CVarShotOnResult(TEXT("ELB.ShotOnResult"), 0,
		TEXT("확인용: 1이면 결과 카드가 뜬 뒤 게임 화면(UI 포함) 스크린샷을 남긴다."));
}
#endif

void AELB_HUD::BeginPlay()
{
	Super::BeginPlay();

	LastProfile = FELB_PlayerProfile();
	ShowTitle();

#if !UE_BUILD_SHIPPING
	QuickStartCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.QuickStart"),
		TEXT("화면을 건너뛰고 게임 모드의 Temporary Profile로 바로 판을 시작한다(확인용)."),
		FConsoleCommandDelegate::CreateUObject(this, &AELB_HUD::QuickStart));
	ScreenCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.Screen"),
		TEXT("확인용으로 화면을 바로 연다. 예: ELB.Screen Profile (Title, Settings, Profile, Fortune, Dex, FoodDex)"),
		FConsoleCommandWithArgsDelegate::CreateUObject(this, &AELB_HUD::HandleScreenCommand));
#endif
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
	else if (Screen == TEXT("Dex"))
	{
		ShowCowDex();
	}
	else if (Screen == TEXT("FoodDex"))
	{
		ShowFoodDex();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ELB_HUD: 사용법: ELB.Screen Title|Settings|Profile|Fortune|Dex|FoodDex"));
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

void AELB_HUD::StartRun(const FELB_PlayerProfile& Profile)
{
	AELB_GameMode* GameMode = GetGameMode();
	if (GameMode == nullptr)
	{
		return;
	}

	LastProfile = Profile;
	ReplaceScreen(EScreen::None, nullptr);
	GameMode->OnRunFinished.RemoveAll(this);
	if (UELB_TransformComponent* TransformComp = GameMode->GetTransformComponent())
	{
		TransformComp->OnSequenceFinished.RemoveAll(this);
		TransformComp->OnSequenceFinished.AddUObject(this, &AELB_HUD::ShowResult);
	}
	else
	{
		GameMode->OnRunFinished.AddUObject(this, &AELB_HUD::ShowResult);
	}
	if (!GameMode->StartRun(Profile))
	{
		ShowTitle();
		return;
	}

	if (MealHudWidget == nullptr)
	{
		MealHudWidget = UELB_MenuWidgetBase::Create<UELB_MealHudWidget>(*this);
		MealHudWidget->AddToViewport();
	}
	if (EatenListWidget == nullptr)
	{
		EatenListWidget = UELB_MenuWidgetBase::Create<UELB_EatenListWidget>(*this);
		EatenListWidget->AddToViewport();
	}
}

void AELB_HUD::ShowCowDex()
{
	ReplaceScreen(EScreen::CowDex, UELB_MenuWidgetBase::Create<UELB_CowDexWidget>(*this));
}

void AELB_HUD::ShowFoodDex()
{
	ReplaceScreen(EScreen::FoodDex, UELB_MenuWidgetBase::Create<UELB_FoodDexWidget>(*this));
}

void AELB_HUD::ToggleEatenList()
{
	const AELB_GameMode* GameMode = GetGameMode();
	if (EatenListWidget != nullptr && GameMode != nullptr && GameMode->IsRunInProgress())
	{
		EatenListWidget->ToggleList();
	}
}

void AELB_HUD::ShowResult()
{
	const AELB_GameMode* GameMode = GetGameMode();
	if (GameMode == nullptr)
	{
		return;
	}

	const FELB_ResultSummary Summary = GameMode->GetResultSummary();
	UELB_ResultCardWidget* Widget = UELB_MenuWidgetBase::Create<UELB_ResultCardWidget>(*this, [&](UELB_ResultCardWidget& NewWidget)
	{
		NewWidget.SetSummary(Summary);
	});
	ReplaceScreen(EScreen::Result, Widget);

#if !UE_BUILD_SHIPPING
	// 확인용: 결과 카드가 그려진 뒤 엔진이 게임 화면(UI 포함)만 스크린샷으로 남긴다. 다른 창은 찍히지 않는다.
	if (CVarShotOnResult.GetValueOnGameThread() > 0)
	{
		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateLambda([]() { FScreenshotRequest::RequestScreenshot(true); }), 1.0f, false);
	}
#endif
}

// 판의 모든 상태(식탁, 점수, 화면)를 처음으로 되돌리기 가장 확실한 방법이라 맵을 다시 연다.
void AELB_HUD::RestartGame()
{
	UE_LOG(LogTemp, Log, TEXT("ELB_HUD: 다시 하기 - 맵을 다시 엽니다."));
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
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
	case EScreen::CowDex:
		ShowCowDex();
		break;
	case EScreen::FoodDex:
		ShowFoodDex();
		break;
	case EScreen::Result:
		ShowResult();
		break;
	case EScreen::None:
		break;
	}
}

void AELB_HUD::ClearScreen()
{
	ReplaceScreen(EScreen::None, nullptr);
}

void AELB_HUD::SetPreviewBanner(const FText& BannerText)
{
	if (PreviewBannerWidget != nullptr)
	{
		PreviewBannerWidget->RemoveFromParent();
		PreviewBannerWidget = nullptr;
	}
	if (!BannerText.IsEmpty())
	{
		PreviewBannerWidget = UELB_MenuWidgetBase::Create<UELB_PreviewBannerWidget>(*this, [&](UELB_PreviewBannerWidget& Widget)
		{
			Widget.SetBannerText(BannerText);
		});
		PreviewBannerWidget->AddToViewport(10);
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

	static const TCHAR* const ScreenNames[] = { TEXT("없음(플레이)"), TEXT("타이틀"), TEXT("설정"), TEXT("프로필"), TEXT("운세"), TEXT("도감"), TEXT("음식 도감"), TEXT("결과") };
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
		StartRun(GameMode->GetTemporaryProfile());
	}
}
