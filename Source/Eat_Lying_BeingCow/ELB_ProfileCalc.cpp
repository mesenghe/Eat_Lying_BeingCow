#include "ELB_ProfileCalc.h"

#include "Engine/DataTable.h"

namespace
{
	// 월·일을 비교하기 쉬운 하나의 수(예: 3월 21일 → 321)로 만든다.
	int32 ToMonthDayKey(int32 Month, int32 Day)
	{
		return Month * 100 + Day;
	}
}

// 시작 날짜 목록의 순서와 상관없이 동작하도록 전부 훑는다.
EELB_ZodiacSign ELB_ProfileCalc::GetZodiacSign(const TArray<FELB_ZodiacStart>& Starts, int32 Month, int32 Day)
{
	const int32 DateKey = ToMonthDayKey(Month, Day);
	const FELB_ZodiacStart* Best = nullptr;
	const FELB_ZodiacStart* Latest = nullptr;

	for (const FELB_ZodiacStart& Start : Starts)
	{
		const int32 StartKey = ToMonthDayKey(Start.Month, Start.Day);
		if (StartKey <= DateKey && (Best == nullptr || StartKey > ToMonthDayKey(Best->Month, Best->Day)))
		{
			Best = &Start;
		}
		if (Latest == nullptr || StartKey > ToMonthDayKey(Latest->Month, Latest->Day))
		{
			Latest = &Start;
		}
	}

	// 1월 1일부터 그해 첫 별자리 시작 전까지는 전년도 마지막 별자리(염소자리)가 이어진다.
	const FELB_ZodiacStart* Found = Best != nullptr ? Best : Latest;
	return Found != nullptr ? Found->Sign : EELB_ZodiacSign::Aries;
}

int32 ELB_ProfileCalc::GetZodiacYear(int32 Year, int32 Month, int32 Day, EELB_ZodiacYearBasis Basis,
	const TMap<int32, FIntPoint>& LunarNewYears, bool& bOutUsedFallback)
{
	bOutUsedFallback = false;
	if (Basis == EELB_ZodiacYearBasis::SolarYear)
	{
		return Year;
	}

	const FIntPoint* NewYear = LunarNewYears.Find(Year);
	if (NewYear == nullptr)
	{
		bOutUsedFallback = true;
		return Year;
	}

	// X는 월, Y는 일이다.
	return ToMonthDayKey(Month, Day) < ToMonthDayKey(NewYear->X, NewYear->Y) ? Year - 1 : Year;
}

// 음수 나머지가 나오지 않게 12를 더해 한 번 더 나눈다.
EELB_ChineseZodiac ELB_ProfileCalc::GetChineseZodiac(int32 ZodiacYear)
{
	return static_cast<EELB_ChineseZodiac>(((ZodiacYear - 1924) % 12 + 12) % 12);
}

int32 ELB_ProfileCalc::GetAge(int32 BirthYear, int32 BirthMonth, int32 BirthDay, int32 TodayYear, int32 TodayMonth, int32 TodayDay)
{
	const bool bBirthdayPassed = ToMonthDayKey(TodayMonth, TodayDay) >= ToMonthDayKey(BirthMonth, BirthDay);
	return TodayYear - BirthYear - (bBirthdayPassed ? 0 : 1);
}

// 낮은 나이 구간부터 확인한다. 구간의 MaxAge까지 포함한다.
float ELB_ProfileCalc::GetAgeTimeScale(const TArray<FELB_AgeTier>& Tiers, float OverAgeTimeScale, int32 Age)
{
	for (const FELB_AgeTier& Tier : Tiers)
	{
		if (Age <= Tier.MaxAge)
		{
			return Tier.TimeScale;
		}
	}
	return OverAgeTimeScale;
}

TArray<FELB_LieDownTier> ELB_ProfileCalc::ScaleLieDownTiers(const TArray<FELB_LieDownTier>& Tiers, float TimeScale)
{
	TArray<FELB_LieDownTier> Scaled = Tiers;
	for (FELB_LieDownTier& Tier : Scaled)
	{
		Tier.MaxSecondsAfterMeal *= TimeScale;
	}
	return Scaled;
}

// 데이터 테이블을 숫자 목록으로 바꾼 뒤 위의 계산 함수를 부른다. 행 구조는 호출하는 쪽에서 확인한다.
bool ELB_ProfileCalc::Evaluate(const FELB_PlayerProfile& Profile, const UDataTable& ZodiacTable, const UDataTable& LunarNewYearTable,
	const TArray<FELB_AgeTier>& AgeTiers, float OverAgeTimeScale, const FDateTime& Today, FELB_ProfileResult& OutResult)
{
	OutResult = FELB_ProfileResult();
	if (!FDateTime::Validate(Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay, 0, 0, 0, 0))
	{
		return false;
	}

	TArray<FELB_ZodiacStart> Starts;
	TArray<FELB_ZodiacRow*> ZodiacRows;
	ZodiacTable.GetAllRows(TEXT("ELB_ProfileCalc::Evaluate"), ZodiacRows);
	for (const FELB_ZodiacRow* Row : ZodiacRows)
	{
		Starts.Add({ Row->Sign, Row->StartMonth, Row->StartDay });
	}
	OutResult.ZodiacSign = GetZodiacSign(Starts, Profile.BirthMonth, Profile.BirthDay);
	for (const FELB_ZodiacRow* Row : ZodiacRows)
	{
		if (Row->Sign == OutResult.ZodiacSign)
		{
			OutResult.LuckyCategory = Row->LuckyCategory;
			OutResult.ZodiacDisplayName = Row->DisplayName;
			break;
		}
	}

	TMap<int32, FIntPoint> LunarNewYears;
	TArray<FELB_LunarNewYearRow*> LunarRows;
	LunarNewYearTable.GetAllRows(TEXT("ELB_ProfileCalc::Evaluate"), LunarRows);
	for (const FELB_LunarNewYearRow* Row : LunarRows)
	{
		LunarNewYears.Add(Row->Year, FIntPoint(Row->Month, Row->Day));
	}
	const int32 ZodiacYear = GetZodiacYear(Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay, Profile.YearBasis,
		LunarNewYears, OutResult.bUsedSolarYearFallback);
	OutResult.ChineseZodiac = GetChineseZodiac(ZodiacYear);

	OutResult.Age = GetAge(Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay, Today.GetYear(), Today.GetMonth(), Today.GetDay());
	OutResult.AgeTimeScale = GetAgeTimeScale(AgeTiers, OverAgeTimeScale, OutResult.Age);
	return true;
}
