// 모든 화면 위젯과 HUD·이름표가 공통으로 쓰는 색상 팔레트, 글자 크기 단계, 둥근 카드·버튼·입력창·게이지 스타일을 정의한다.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"

// 공통 버튼의 역할 구분.
enum class EELB_ButtonTone : uint8
{
	Secondary,	// 일반·보조·선택 전 버튼(따뜻한 오트밀 크림)
	Primary,	// 주요 진행 버튼(시작, 다음, 먹으러 가기, 다시 하기 — 버터 골드)
	Selected	// 토글 묶음에서 현재 고른 버튼(선명한 허니 골드)
};

namespace ELB_UITheme
{
	// 전 화면 통일 글자 크기 5단계.
	inline constexpr int32 HeroTitleSize = 48;
	inline constexpr int32 ScreenTitleSize = 36;
	inline constexpr int32 EmphasisSize = 25;
	inline constexpr int32 BodySize = 21;
	inline constexpr int32 ButtonTextSize = 22;
	inline constexpr int32 CaptionSize = 16;

	// 크림색 메뉴 카드 위에서 쓰는 잉크 색상.
	FLinearColor GetInkPrimary();
	FLinearColor GetInkSecondary();
	FLinearColor GetInkAccent();
	FLinearColor GetInkSuccess();
	FLinearColor GetInkError();

	// 어두운 플레이 HUD·이름표 위에서 쓰는 밝은 글자 색상.
	FLinearColor GetOverlayTitleColor();
	FLinearColor GetOverlayTextColor();
	FLinearColor GetOverlayMutedColor();
	FLinearColor GetOverlayAccentColor();

	// 전체 화면 메뉴 뒤쪽에 원룸이 은은히 비치게 하는 반투명 딤 색상.
	FLinearColor GetBackdropDimColor();

	// 중앙 메뉴 카드, 안쪽 구역 상자, 구석 HUD, 식탁 음식 이름표, 도감 카드용 둥근 브러시.
	const FSlateBrush& GetMainCardBrush();
	const FSlateBrush& GetSectionCardBrush();
	const FSlateBrush& GetCornerHudBrush();
	const FSlateBrush& GetFoodLabelBrush();
	const FSlateBrush& GetDexFoundCardBrush();
	const FSlateBrush& GetDexLockedCardBrush();

	// 역할별 공통 둥근 버튼·숫자 입력창·배율 게이지 스타일.
	const FButtonStyle& GetButtonStyle(EELB_ButtonTone Tone);
	const FSpinBoxStyle& GetSpinBoxStyle();
	const FProgressBarStyle& GetGaugeStyle();
}
