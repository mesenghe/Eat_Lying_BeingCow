// 화면 흐름(타이틀 → 설정 / 도감 / 프로필 → 운세, 9끼 뒤 결과 카드 → 다시 하기)을 맡는다. 화면 위젯을 만들고 바꾸며, 흐름이 끝나면 게임 모드에 판 시작을 요청하고 플레이 HUD를 띄운다.

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameTypes.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/HUD.h"
#include "ELB_HUD.generated.h"

class AELB_GameMode;
class IConsoleObject;
class UELB_EatenListWidget;
class UELB_MenuWidgetBase;
struct FCompositeFont;

UCLASS()
class EAT_LYING_BEINGCOW_API AELB_HUD : public AHUD
{
	GENERATED_BODY()

public:
	// 타이틀 화면을 보여 준다.
	void ShowTitle();

	// 설정(언어) 화면을 보여 준다.
	void ShowSettings();

	// 프로필 입력 화면을 보여 준다. 직전에 입력한 값이 있으면 이어서 보여 준다.
	void ShowProfile();

	// 프로필로 계산한 운세 화면을 보여 준다. 계산할 수 없으면 프로필 화면에 머문다.
	void ShowFortune(const FELB_PlayerProfile& Profile);

	// 화면을 모두 닫고 게임 모드에 판 시작을 요청한 뒤 플레이 HUD를 띄운다.
	void StartRun(const FELB_PlayerProfile& Profile);

	// 도감 화면을 보여 준다.
	void ShowCowDex();

	// 음식 도감 화면을 보여 준다.
	void ShowFoodDex();

	// 플레이 중 먹은 음식 목록을 펼치거나 접는다.
	void ToggleEatenList();

	// 9끼 판정 결과 카드를 보여 준다. 게임 모드가 판을 끝내면 불린다.
	void ShowResult();

	// 맵을 다시 열어 타이틀부터 새 판을 시작한다. 도감 기록과 언어는 게임 인스턴스에 남는다.
	void RestartGame();

	// 언어를 바꾸고 지금 화면을 새 언어로 다시 만든다.
	void ChangeLanguage(EELB_Language NewLanguage);

	// 열려 있는 전체 화면 메뉴 위젯을 닫는다(확인용 미리보기 등).
	void ClearScreen();

	// 왼쪽 위에 한 줄 안내 배너를 띄우거나 비운다(확인용 소 외형 미리보기 등).
	void SetPreviewBanner(const FText& BannerText);

	// 화면 문구 글꼴. 게임 모드에 지정한 글꼴 면을 쓰고, 없으면 엔진 기본 글꼴을 쓴다.
	FSlateFontInfo GetFont(int32 Size, bool bBold) const;

	// 마지막으로 입력한 프로필(다시 하기 전까지 프로필 화면에 이어서 보여 줌).
	const FELB_PlayerProfile& GetLastProfile() const { return LastProfile; }

	AELB_GameMode* GetGameMode() const;

protected:
	// 타이틀 화면을 띄우고 임시 콘솔 명령을 등록한다.
	virtual void BeginPlay() override;

	// 임시 콘솔 명령을 지운다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EScreen : uint8
	{
		None,
		Title,
		Settings,
		Profile,
		Fortune,
		CowDex,
		FoodDex,
		Result
	};

	// 지금 화면 위젯을 닫고 새 위젯을 띄운다.
	void ReplaceScreen(EScreen NewScreen, UELB_MenuWidgetBase* NewWidget);

	// 화면을 건너뛰고 게임 모드의 임시 프로필로 바로 시작한다(콘솔 명령 ELB.QuickStart).
	void QuickStart();

	// 확인용으로 화면을 바로 연다(콘솔 명령 ELB.Screen Title|Settings|Profile|Fortune|Dex). 운세는 마지막 프로필로 연다.
	void HandleScreenCommand(const TArray<FString>& Args);

	IConsoleObject* ScreenCommand = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UELB_MenuWidgetBase> CurrentWidget;

	// 플레이 중 왼쪽 위 HUD. 판을 시작할 때 만든다.
	UPROPERTY(Transient)
	TObjectPtr<UELB_MenuWidgetBase> MealHudWidget;

	// 플레이 중 오른쪽 위 먹은 음식 목록. 판을 시작할 때 만든다.
	UPROPERTY(Transient)
	TObjectPtr<UELB_EatenListWidget> EatenListWidget;

	// 확인용 미리보기에서 왼쪽 위에 띄우는 안내 위젯.
	UPROPERTY(Transient)
	TObjectPtr<UELB_MenuWidgetBase> PreviewBannerWidget;

	EScreen CurrentScreen = EScreen::None;

	FELB_PlayerProfile LastProfile;

	// 글꼴 면을 굵기별로 묶은 글꼴. 처음 필요할 때 만든다.
	mutable TSharedPtr<FCompositeFont> CompositeFont;

	IConsoleObject* QuickStartCommand = nullptr;
};
