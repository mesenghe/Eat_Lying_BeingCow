// 프로필 계산(ELB_ProfileCalc)을 별자리·띠·나이 경계 날짜로 검증한다. 에디터의 Session Frontend → Automation에서 `EatLyingBeingCow`로 찾아 실행한다.

#include "../ELB_ProfileCalc.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	// GDD 9번 `별자리 → 행운 계열` 표의 시작 날짜. 일부러 표 순서를 섞어 순서와 상관없이 동작하는지도 본다.
	TArray<FELB_ZodiacStart> MakeZodiacStarts()
	{
		return {
			{ EELB_ZodiacSign::Capricorn, 12, 25 }, { EELB_ZodiacSign::Aries, 3, 21 }, { EELB_ZodiacSign::Taurus, 4, 20 },
			{ EELB_ZodiacSign::Gemini, 5, 21 }, { EELB_ZodiacSign::Cancer, 6, 22 }, { EELB_ZodiacSign::Leo, 7, 23 },
			{ EELB_ZodiacSign::Virgo, 8, 23 }, { EELB_ZodiacSign::Libra, 9, 23 }, { EELB_ZodiacSign::Scorpio, 10, 23 },
			{ EELB_ZodiacSign::Sagittarius, 11, 23 }, { EELB_ZodiacSign::Aquarius, 1, 20 }, { EELB_ZodiacSign::Pisces, 2, 19 },
		};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_ProfileCalcZodiacSignTest, "EatLyingBeingCow.ProfileCalc.ZodiacSign",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 별자리가 바뀌는 날 전후와 해가 바뀌는 구간을 확인한다.
bool FELB_ProfileCalcZodiacSignTest::RunTest(const FString& Parameters)
{
	const TArray<FELB_ZodiacStart> Starts = MakeZodiacStarts();
	TestTrue(TEXT("3/20은 물고기자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 3, 20) == EELB_ZodiacSign::Pisces);
	TestTrue(TEXT("3/21은 양자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 3, 21) == EELB_ZodiacSign::Aries);
	TestTrue(TEXT("12/24는 사수자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 12, 24) == EELB_ZodiacSign::Sagittarius);
	TestTrue(TEXT("12/25는 염소자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 12, 25) == EELB_ZodiacSign::Capricorn);
	TestTrue(TEXT("1/1은 염소자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 1, 1) == EELB_ZodiacSign::Capricorn);
	TestTrue(TEXT("1/19는 염소자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 1, 19) == EELB_ZodiacSign::Capricorn);
	TestTrue(TEXT("1/20은 물병자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 1, 20) == EELB_ZodiacSign::Aquarius);
	TestTrue(TEXT("2/18은 물병자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 2, 18) == EELB_ZodiacSign::Aquarius);
	TestTrue(TEXT("2/19는 물고기자리"), ELB_ProfileCalc::GetZodiacSign(Starts, 2, 19) == EELB_ZodiacSign::Pisces);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_ProfileCalcChineseZodiacTest, "EatLyingBeingCow.ProfileCalc.ChineseZodiac",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 양력 1월 1일 전후, 음력 설 전후의 띠와 날짜표에 없는 해를 확인한다(GDD 13번 검증 기준).
bool FELB_ProfileCalcChineseZodiacTest::RunTest(const FString& Parameters)
{
	TMap<int32, FIntPoint> LunarNewYears;
	LunarNewYears.Add(1985, FIntPoint(2, 20));
	bool bFallback = false;

	TestTrue(TEXT("1924년은 쥐띠"), ELB_ProfileCalc::GetChineseZodiac(1924) == EELB_ChineseZodiac::Rat);
	TestTrue(TEXT("1985년은 소띠"), ELB_ProfileCalc::GetChineseZodiac(1985) == EELB_ChineseZodiac::Ox);
	TestTrue(TEXT("2000년은 용띠"), ELB_ProfileCalc::GetChineseZodiac(2000) == EELB_ChineseZodiac::Dragon);
	TestTrue(TEXT("1923년은 돼지띠"), ELB_ProfileCalc::GetChineseZodiac(1923) == EELB_ChineseZodiac::Pig);

	TestEqual(TEXT("양력 기준 1984-12-31은 1984년"),
		ELB_ProfileCalc::GetZodiacYear(1984, 12, 31, EELB_ZodiacYearBasis::SolarYear, LunarNewYears, bFallback), 1984);
	TestEqual(TEXT("양력 기준 1985-01-01은 1985년"),
		ELB_ProfileCalc::GetZodiacYear(1985, 1, 1, EELB_ZodiacYearBasis::SolarYear, LunarNewYears, bFallback), 1985);
	TestEqual(TEXT("음력 기준 1985-02-19(설 전날)는 1984년"),
		ELB_ProfileCalc::GetZodiacYear(1985, 2, 19, EELB_ZodiacYearBasis::LunarNewYear, LunarNewYears, bFallback), 1984);
	TestFalse(TEXT("날짜표에 있는 해는 대체 계산 안 함"), bFallback);
	TestEqual(TEXT("음력 기준 1985-02-20(설날)은 1985년"),
		ELB_ProfileCalc::GetZodiacYear(1985, 2, 20, EELB_ZodiacYearBasis::LunarNewYear, LunarNewYears, bFallback), 1985);

	TestEqual(TEXT("날짜표에 없는 해는 양력 연도"),
		ELB_ProfileCalc::GetZodiacYear(1990, 1, 1, EELB_ZodiacYearBasis::LunarNewYear, LunarNewYears, bFallback), 1990);
	TestTrue(TEXT("날짜표에 없는 해는 대체 계산 표시"), bFallback);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_ProfileCalcAgeTest, "EatLyingBeingCow.ProfileCalc.Age",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 생일 전날과 당일, 2월 29일생, 나이 계수 구간 경계를 확인한다.
bool FELB_ProfileCalcAgeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("생일 전날은 25세"), ELB_ProfileCalc::GetAge(2000, 3, 10, 2026, 3, 9), 25);
	TestEqual(TEXT("생일 당일은 26세"), ELB_ProfileCalc::GetAge(2000, 3, 10, 2026, 3, 10), 26);
	TestEqual(TEXT("2월 29일생은 평년 2/28에 아직 20세"), ELB_ProfileCalc::GetAge(2004, 2, 29, 2025, 2, 28), 20);
	TestEqual(TEXT("2월 29일생은 평년 3/1에 21세"), ELB_ProfileCalc::GetAge(2004, 2, 29, 2025, 3, 1), 21);

	const TArray<FELB_AgeTier> Tiers = { FELB_AgeTier(19, 0.8f), FELB_AgeTier(39, 1.0f), FELB_AgeTier(59, 1.2f) };
	TestEqual(TEXT("19세는 x0.8"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 19), 0.8f);
	TestEqual(TEXT("20세는 x1.0"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 20), 1.0f);
	TestEqual(TEXT("39세는 x1.0"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 39), 1.0f);
	TestEqual(TEXT("40세는 x1.2"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 40), 1.2f);
	TestEqual(TEXT("59세는 x1.2"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 59), 1.2f);
	TestEqual(TEXT("60세는 x1.4"), ELB_ProfileCalc::GetAgeTimeScale(Tiers, 1.4f, 60), 1.4f);

	const TArray<FELB_LieDownTier> Scaled = ELB_ProfileCalc::ScaleLieDownTiers(
		{ FELB_LieDownTier(2.0f, 2.0f), FELB_LieDownTier(5.0f, 1.5f), FELB_LieDownTier(10.0f, 1.0f) }, 0.8f);
	TestEqual(TEXT("x0.8이면 즉시 구간은 1.6초까지"), Scaled[0].MaxSecondsAfterMeal, 1.6f);
	TestEqual(TEXT("x0.8이면 마지막 구간은 8초까지"), Scaled[2].MaxSecondsAfterMeal, 8.0f);
	TestEqual(TEXT("배율 값은 그대로"), Scaled[0].Multiplier, 2.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
