// 양력 생년월일로 별자리, 띠, 만 나이, 나이 계수, 행운 계열을 계산한다. 숫자 계산 함수는 월드나 액터에 의존하지 않아 자동 테스트로 검증할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"

class UDataTable;

// 별자리 하나가 시작하는 양력 날짜.
struct FELB_ZodiacStart
{
	EELB_ZodiacSign Sign = EELB_ZodiacSign::Aries;
	int32 Month = 1;
	int32 Day = 1;
};

// 프로필 계산 결과. 판 시작에 한 번 계산해 그 판 동안 쓴다.
struct FELB_ProfileResult
{
	EELB_ZodiacSign ZodiacSign = EELB_ZodiacSign::Aries;

	// 별자리로 정해지는 행운 계열. 별자리 데이터가 없으면 비어 있다.
	TOptional<EELB_CowCategory> LuckyCategory;

	// 화면에 보일 별자리 이름. 데이터에 없으면 비어 있다.
	FText ZodiacDisplayName;

	EELB_ChineseZodiac ChineseZodiac = EELB_ChineseZodiac::Rat;

	// 음력 설 기준인데 설날 날짜표에 그해가 없어 양력 연도 기준으로 계산했으면 true.
	bool bUsedSolarYearFallback = false;

	int32 Age = 0;

	// 눕기 배율 구간의 초와 식후 최대 시간에 곱하는 나이 계수.
	float AgeTimeScale = 1.0f;
};

namespace ELB_ProfileCalc
{
	// 시작 날짜가 그 날짜와 같거나 앞선 별자리 중 가장 늦은 것을 고른다. 1월 초처럼 해를 넘긴 날짜는 가장 늦게 시작하는 별자리다.
	EAT_LYING_BEINGCOW_API EELB_ZodiacSign GetZodiacSign(const TArray<FELB_ZodiacStart>& Starts, int32 Month, int32 Day);

	// 띠 계산에 쓰는 연도. 음력 설 기준이면 그해 설날 전의 생일은 전년도로 본다. 날짜표에 그해가 없으면 양력 연도를 쓰고 bOutUsedFallback을 true로 한다.
	EAT_LYING_BEINGCOW_API int32 GetZodiacYear(int32 Year, int32 Month, int32 Day, EELB_ZodiacYearBasis Basis,
		const TMap<int32, FIntPoint>& LunarNewYears, bool& bOutUsedFallback);

	// 연도의 띠. 1924년(쥐띠)부터 12년마다 돈다.
	EAT_LYING_BEINGCOW_API EELB_ChineseZodiac GetChineseZodiac(int32 ZodiacYear);

	// 오늘 날짜 기준 만 나이. 생일이 지나지 않았으면 한 살 적다. 2월 29일생은 평년에 3월 1일부터 한 살 더한다.
	EAT_LYING_BEINGCOW_API int32 GetAge(int32 BirthYear, int32 BirthMonth, int32 BirthDay, int32 TodayYear, int32 TodayMonth, int32 TodayDay);

	// 나이가 처음 들어가는 구간의 나이 계수. 모든 구간을 넘으면 OverAgeTimeScale.
	EAT_LYING_BEINGCOW_API float GetAgeTimeScale(const TArray<FELB_AgeTier>& Tiers, float OverAgeTimeScale, int32 Age);

	// 눕기 배율 구간의 끝 초에 나이 계수를 곱한 새 구간 목록.
	EAT_LYING_BEINGCOW_API TArray<FELB_LieDownTier> ScaleLieDownTiers(const TArray<FELB_LieDownTier>& Tiers, float TimeScale);

	// 프로필과 데이터 테이블(DT_Zodiacs, DT_LunarNewYear)로 전체 결과를 계산한다. 생년월일이 날짜로 맞지 않으면 false.
	EAT_LYING_BEINGCOW_API bool Evaluate(const FELB_PlayerProfile& Profile, const UDataTable& ZodiacTable, const UDataTable& LunarNewYearTable,
		const TArray<FELB_AgeTier>& AgeTiers, float OverAgeTimeScale, const FDateTime& Today, FELB_ProfileResult& OutResult);
}
