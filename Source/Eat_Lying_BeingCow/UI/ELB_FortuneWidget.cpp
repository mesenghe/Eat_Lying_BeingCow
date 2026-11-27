#include "ELB_FortuneWidget.h"

#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "ELB_HUD.h"

namespace
{
	// UENUM 값의 영어 이름(Rat, Korea 등). 문구 테이블 키를 만들 때 쓴다.
	template <typename TEnum>
	FString GetFortuneEnumName(TEnum Value)
	{
		return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value));
	}
}

void UELB_FortuneWidget::SetFortune(const FELB_PlayerProfile& InProfile, const FELB_ProfileResult& InResult)
{
	Profile = InProfile;
	Result = InResult;
}

void UELB_FortuneWidget::BuildContent(UVerticalBox& Content)
{
	AddText(Content, UIText(TEXT("Fortune_Title")), 44, true);

	AddText(Content, FText::Format(UIText(TEXT("Fortune_Zodiac")), Result.ZodiacDisplayName), 28);

	const FText AnimalName = FText::FromStringTable(TEXT("ST_Zodiacs"), FString(TEXT("Animal_")) + GetFortuneEnumName(Result.ChineseZodiac));
	const FText BasisName = UIText(Profile.YearBasis == EELB_ZodiacYearBasis::SolarYear ? TEXT("Basis_Solar") : TEXT("Basis_Lunar"));
	AddText(Content, FText::Format(UIText(TEXT("Fortune_ChineseZodiac")), AnimalName, BasisName), 28);

	// 행운 계열 이름은 소 문구 테이블의 나라 이름(Country_Korea 등)을 쓴다.
	const FText LuckyName = Result.LuckyCategory.IsSet()
		? FText::FromStringTable(TEXT("ST_Cows"), FString(TEXT("Country_")) + GetFortuneEnumName(Result.LuckyCategory.GetValue()))
		: UIText(TEXT("Fortune_NoLucky"));
	AddText(Content, FText::Format(UIText(TEXT("Fortune_Lucky")), LuckyName), 30, true);

	if (Result.ChineseZodiac == EELB_ChineseZodiac::Ox)
	{
		AddText(Content, UIText(TEXT("Fortune_OxBonus")), 22);
	}

	UHorizontalBox* ButtonRow = AddRow(Content);
	AddButton(*ButtonRow, UIText(TEXT("Common_Back")), GET_FUNCTION_NAME_CHECKED(UELB_FortuneWidget, HandleBack));
	AddButton(*ButtonRow, UIText(TEXT("Common_Next")), GET_FUNCTION_NAME_CHECKED(UELB_FortuneWidget, HandleNext), 30);
}

void UELB_FortuneWidget::HandleNext()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowTargetSelect(Profile);
	}
}

void UELB_FortuneWidget::HandleBack()
{
	if (AELB_HUD* Hud = GetHud())
	{
		Hud->ShowProfile();
	}
}
