// 화면 위젯들의 공통 바탕. 전체 화면 메뉴는 반투명 딤 + 해상도 맞춤 ScaleBox + 둥근 크림 카드로, 구석 표시는 고정 폭 다크 카드로 만들고 공통 글자·버튼 도우미를 준다.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ELB_UITheme.h"
#include "Templates/Function.h"
#include "Types/SlateEnums.h"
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

	// true면 전체 화면 메뉴 대신 왼쪽 위 반투명 카드로 만들고 클릭을 통과시킨다(플레이 중 HUD·안내 배너).
	virtual bool IsCornerOverlay() const { return false; }

	// 구석 표시 카드의 고정 너비. 0이면 내용에 맞춘다.
	virtual float GetOverlayWidth() const { return 0.0f; }

	// true면 구석 표시를 왼쪽 위 대신 오른쪽 위에 둔다.
	virtual bool IsOverlayOnRight() const { return false; }

	// 전체 화면 메뉴 카드의 가로 위치. 뒤쪽 장면을 가리면 안 되는 화면만 바꾼다.
	virtual EHorizontalAlignment GetMenuCardAlignment() const { return HAlign_Center; }

	// 전체 화면 메뉴 뒤쪽을 덮는 반투명 색.
	virtual FLinearColor GetBackdropColor() const { return ELB_UITheme::GetBackdropDimColor(); }

	// ST_UI 문구 테이블의 문구.
	static FText UIText(const TCHAR* Key);

	// 테마 규칙에 맞춘 글자를 붙인다. WrapWidth > 0이면 지정 폭에서 자동 줄바꿈한다.
	UTextBlock* AddText(UPanelWidget& Parent, const FText& Text, int32 Size = ELB_UITheme::BodySize, bool bBold = false, float WrapWidth = 0.0f);

	// 안쪽 구역을 감싸는 둥근 양피지 톤 보조 상자를 만들고 그 안의 세로 목록을 돌려준다.
	UVerticalBox* AddSectionCard(UPanelWidget& Parent, float MinWidth = 460.0f);

	// 둥근 테마 버튼을 붙이고 클릭 시 이 위젯의 UFUNCTION HandlerName을 부른다. MinWidth > 0이면 버튼 최소 가로폭을 맞춘다.
	UButton* AddButton(UPanelWidget& Parent, const FText& Label, FName HandlerName,
		int32 Size = ELB_UITheme::ButtonTextSize, EELB_ButtonTone Tone = EELB_ButtonTone::Secondary, float MinWidth = 0.0f);

	// 가로 한 줄을 붙인다.
	UHorizontalBox* AddRow(UPanelWidget& Parent);

	// 토글 버튼 묶음에서 선택된 버튼은 Selected 스타일로, 나머지는 Secondary 스타일로 바꾼다.
	static void SetButtonSelected(UButton* Button, bool bSelected);

	AELB_HUD* GetHud() const { return OwnerHud.Get(); }

private:
	static APlayerController* GetOwningPlayerFor(const AELB_HUD& Hud);

	// 어떤 버튼이든 클릭되면 공통 버튼 효과음을 재생한다.
	UFUNCTION()
	void HandleAnyButtonClicked();

	// 전체 메뉴 또는 구석 표시의 공통 카드 트리를 만들고 BuildContent를 부른다.
	void BuildRoot();

	TWeakObjectPtr<AELB_HUD> OwnerHud;
};
