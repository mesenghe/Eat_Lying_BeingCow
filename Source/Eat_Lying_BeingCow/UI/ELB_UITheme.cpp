#include "ELB_UITheme.h"

#include "Brushes/SlateRoundedBoxBrush.h"

namespace
{
	const FLinearColor EspressoOutline(0.22f, 0.14f, 0.09f, 1.0f);
	const FLinearColor SoftBrownOutline(0.56f, 0.43f, 0.30f, 1.0f);

	FButtonStyle MakeRoundedButtonStyle(
		const FLinearColor& NormalFill,
		const FLinearColor& HoveredFill,
		const FLinearColor& PressedFill,
		const FLinearColor& OutlineColor,
		float OutlineWidth)
	{
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(NormalFill, 14.0f, OutlineColor, OutlineWidth));
		Style.SetHovered(FSlateRoundedBoxBrush(HoveredFill, 14.0f, OutlineColor, OutlineWidth));
		Style.SetPressed(FSlateRoundedBoxBrush(PressedFill, 14.0f, OutlineColor, OutlineWidth));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.78f, 0.74f, 0.68f, 0.65f), 14.0f, SoftBrownOutline, 1.5f));
		Style.SetNormalPadding(FMargin(24.0f, 9.0f));
		Style.SetPressedPadding(FMargin(24.0f, 11.0f, 24.0f, 7.0f));
		return Style;
	}
}

namespace ELB_UITheme
{
	FLinearColor GetInkPrimary()
	{
		return FLinearColor(0.13f, 0.08f, 0.05f, 1.0f);
	}

	FLinearColor GetInkSecondary()
	{
		return FLinearColor(0.36f, 0.25f, 0.17f, 1.0f);
	}

	FLinearColor GetInkAccent()
	{
		return FLinearColor(0.66f, 0.32f, 0.03f, 1.0f);
	}

	FLinearColor GetInkSuccess()
	{
		return FLinearColor(0.11f, 0.46f, 0.19f, 1.0f);
	}

	FLinearColor GetInkError()
	{
		return FLinearColor(0.78f, 0.16f, 0.14f, 1.0f);
	}

	FLinearColor GetOverlayTitleColor()
	{
		return FLinearColor(1.0f, 0.87f, 0.48f, 1.0f);
	}

	FLinearColor GetOverlayTextColor()
	{
		return FLinearColor(0.98f, 0.96f, 0.91f, 1.0f);
	}

	FLinearColor GetOverlayMutedColor()
	{
		return FLinearColor(0.56f, 0.52f, 0.47f, 1.0f);
	}

	FLinearColor GetOverlayAccentColor()
	{
		return FLinearColor(0.96f, 0.82f, 0.56f, 1.0f);
	}

	FLinearColor GetBackdropDimColor()
	{
		return FLinearColor(0.05f, 0.04f, 0.03f, 0.50f);
	}

	const FSlateBrush& GetMainCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.97f, 0.93f, 0.85f, 0.98f), 22.0f, EspressoOutline, 3.0f);
		return Brush;
	}

	const FSlateBrush& GetSectionCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.91f, 0.85f, 0.74f, 1.0f), 14.0f, SoftBrownOutline, 1.5f);
		return Brush;
	}

	const FSlateBrush& GetCornerHudBrush()
	{
		static const FSlateRoundedBoxBrush Brush(
			FLinearColor(0.08f, 0.06f, 0.05f, 0.86f), 16.0f, FLinearColor(0.88f, 0.70f, 0.34f, 0.70f), 2.0f);
		return Brush;
	}

	const FSlateBrush& GetFoodLabelBrush()
	{
		static const FSlateRoundedBoxBrush Brush(
			FLinearColor(0.07f, 0.05f, 0.04f, 0.84f), 7.0f, FLinearColor(0.88f, 0.70f, 0.34f, 0.60f), 1.0f);
		return Brush;
	}

	const FSlateBrush& GetDexFoundCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.99f, 0.96f, 0.90f, 1.0f), 12.0f, EspressoOutline, 2.0f);
		return Brush;
	}

	const FSlateBrush& GetDexLockedCardBrush()
	{
		static const FSlateRoundedBoxBrush Brush(
			FLinearColor(0.79f, 0.73f, 0.64f, 0.95f), 12.0f, FLinearColor(0.45f, 0.36f, 0.28f, 0.90f), 1.5f);
		return Brush;
	}

	const FButtonStyle& GetButtonStyle(EELB_ButtonTone Tone)
	{
		static const FButtonStyle SecondaryStyle = MakeRoundedButtonStyle(
			FLinearColor(0.89f, 0.82f, 0.70f, 1.0f),
			FLinearColor(0.95f, 0.90f, 0.80f, 1.0f),
			FLinearColor(0.79f, 0.71f, 0.58f, 1.0f),
			EspressoOutline, 2.0f);

		static const FButtonStyle PrimaryStyle = MakeRoundedButtonStyle(
			FLinearColor(0.98f, 0.73f, 0.20f, 1.0f),
			FLinearColor(1.0f, 0.82f, 0.34f, 1.0f),
			FLinearColor(0.87f, 0.61f, 0.12f, 1.0f),
			EspressoOutline, 2.5f);

		static const FButtonStyle SelectedStyle = MakeRoundedButtonStyle(
			FLinearColor(1.0f, 0.78f, 0.26f, 1.0f),
			FLinearColor(1.0f, 0.85f, 0.40f, 1.0f),
			FLinearColor(0.90f, 0.66f, 0.16f, 1.0f),
			EspressoOutline, 2.5f);

		switch (Tone)
		{
		case EELB_ButtonTone::Primary:
			return PrimaryStyle;
		case EELB_ButtonTone::Selected:
			return SelectedStyle;
		case EELB_ButtonTone::Secondary:
		default:
			return SecondaryStyle;
		}
	}

	const FSpinBoxStyle& GetSpinBoxStyle()
	{
		static const FSpinBoxStyle Style = []()
		{
			FSpinBoxStyle S;
			S.SetBackgroundBrush(FSlateRoundedBoxBrush(FLinearColor(1.0f, 0.98f, 0.94f, 1.0f), 10.0f, EspressoOutline, 2.0f));
			S.SetHoveredBackgroundBrush(FSlateRoundedBoxBrush(FLinearColor(1.0f, 1.0f, 0.97f, 1.0f), 10.0f, EspressoOutline, 2.0f));
			S.SetActiveFillBrush(FSlateRoundedBoxBrush(FLinearColor(0.98f, 0.86f, 0.56f, 0.45f), 8.0f, FLinearColor::Transparent, 0.0f));
			S.SetHoveredFillBrush(FSlateRoundedBoxBrush(FLinearColor(0.98f, 0.86f, 0.56f, 0.30f), 8.0f, FLinearColor::Transparent, 0.0f));
			S.SetInactiveFillBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 8.0f, FLinearColor::Transparent, 0.0f));
			S.SetArrowsImage(FSlateNoResource());
			S.SetTextPadding(FMargin(10.0f, 4.0f));
			return S;
		}();
		return Style;
	}

	const FProgressBarStyle& GetGaugeStyle()
	{
		static const FProgressBarStyle Style = []()
		{
			FProgressBarStyle S;
			S.SetBackgroundImage(FSlateRoundedBoxBrush(
				FLinearColor(0.18f, 0.15f, 0.13f, 0.95f), 6.0f, FLinearColor(0.45f, 0.38f, 0.30f, 0.80f), 1.0f));
			S.SetFillImage(FSlateRoundedBoxBrush(FLinearColor::White, 6.0f, FLinearColor::Transparent, 0.0f));
			return S;
		}();
		return Style;
	}
}
