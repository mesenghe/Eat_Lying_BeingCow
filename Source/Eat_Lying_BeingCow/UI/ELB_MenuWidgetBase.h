// 화면 위젯들의 공통 바탕. 위젯 에셋 없이 C++에서 위젯 트리(어두운 전체 배경 + 가운데 세로 목록, 또는 왼쪽 위 반투명 칸)를 만들고, 글자·버튼을 붙이는 도우미를 준다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/Function.h"
#include "ELB_MenuWidgetBase.generated.h"

class AELB_HUD;
class UButton;
class UHorizontalBox;
class UPanelWidget;
class UTextBlock;
class UVerticalBox;

UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API UELB_MenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	// 위젯을 만들고, BeforeBuild로 값을 넘긴 뒤 화면 내용을 만든다. 화면에 붙이는 일은 HUD가 한다.
	template <typename TWidget>
	static TWidget* Create(AELB_HUD& Hud, TFunctionRef<void(TWidget&)> BeforeBuild = [](TWidget&) {})
	{
		TWidget* Widget = CreateWidget<TWidget>(GetOwningPlayerFor(Hud), TWidget::StaticClass());
		if (Widget != nullptr)
		{
			Widget->OwnerHud = &Hud;
			BeforeBuild(*Widget);
			Widget->BuildRoot();
		}
		return Widget;
	}

protected:
	// 화면마다 세로 목록 안에 글자와 버튼을 채운다.
	virtual void BuildContent(UVerticalBox& Content) {}

	// true면 전체 화면 배경 대신 왼쪽 위 작은 반투명 칸으로 만들고 클릭을 통과시킨다(플레이 중 HUD).
	virtual bool IsCornerOverlay() const { return false; }

	// ST_UI 문구 테이블의 문구.
	static FText UIText(const TCHAR* Key);

	// 가운데 정렬 글자를 붙인다.
	UTextBlock* AddText(UPanelWidget& Parent, const FText& Text, int32 Size, bool bBold = false);

	// 글자가 든 버튼을 붙이고, 누르면 이 위젯의 UFUNCTION HandlerName을 부른다.
	UButton* AddButton(UPanelWidget& Parent, const FText& Label, FName HandlerName, int32 Size = 26);

	// 가로 한 줄을 붙인다.
	UHorizontalBox* AddRow(UPanelWidget& Parent);

	// 고를 수 있는 버튼 묶음에서 고른 버튼을 밝게 칠한다.
	static void SetButtonSelected(UButton* Button, bool bSelected);

	AELB_HUD* GetHud() const { return OwnerHud.Get(); }

private:
	static APlayerController* GetOwningPlayerFor(const AELB_HUD& Hud);

	// 어두운 전체 배경과 가운데 세로 목록을 만들고 BuildContent를 부른다.
	void BuildRoot();

	TWeakObjectPtr<AELB_HUD> OwnerHud;
};
