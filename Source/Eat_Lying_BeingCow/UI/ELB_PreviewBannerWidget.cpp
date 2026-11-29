#include "ELB_PreviewBannerWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"

void UELB_PreviewBannerWidget::SetBannerText(const FText& InText)
{
	PendingText = InText;
	if (BannerTextBlock != nullptr)
	{
		BannerTextBlock->SetText(PendingText);
	}
}

void UELB_PreviewBannerWidget::BuildContent(UVerticalBox& Content)
{
	BannerTextBlock = AddText(Content, PendingText, 28, true);
}
