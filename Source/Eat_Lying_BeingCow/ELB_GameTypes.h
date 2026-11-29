// 게임 전체가 함께 쓰는 데이터 형식(소 계열 목록, 음식·소·별자리·설날 데이터 테이블의 행 구조, 프로필, 눕기 배율·나이 구간)을 정의한다.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Misc/EnumRange.h"
#include "UObject/SoftObjectPtr.h"
#include "ELB_GameTypes.generated.h"

class UMaterialInterface;
class UStaticMesh;

// 음식 태그이자 결과 소를 정하는 계열. GDD 8번 `소 도감`의 13개다. 새 계열은 끝에 추가한다.
// CSV에서는 이 이름(Dairy, Korea 등)으로 적는다.
UENUM(BlueprintType)
enum class EELB_CowCategory : uint8
{
	Dairy,
	Korea,
	Japan,
	USA,
	UK,
	India,
	China,
	Italy,
	Switzerland,
	France,
	Spain,
	Brazil,
	Himalaya,
	Count UMETA(Hidden)
};

// 판정에서 모든 계열을 정해진 순서로 돌 수 있게 한다. 동점이면 이 순서가 앞선 계열이 이긴다.
ENUM_RANGE_BY_COUNT(EELB_CowCategory, EELB_CowCategory::Count);

// 음식 데이터 테이블(DT_Foods)의 한 행. 행 이름은 음식 ID로 쓴다.
USTRUCT(BlueprintType)
struct FELB_FoodRow : public FTableRowBase
{
	GENERATED_BODY()

	// 화면에 보이는 음식 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	FText DisplayName;

	// 이 음식을 먹으면 점수가 쌓이는 계열 1~2개. 화면에는 보이지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	TArray<EELB_CowCategory> Tags;

	// 태그 전체에 나눠 줄 기본점수. 태그가 2개면 반씩 받는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food", meta = (ClampMin = "0.0"))
	float BaseScore = 10.0f;

	// 식탁 자리에 올려 둘 로우폴리 3D 음식 정적 메시. 국기나 계열 표시는 넣지 않는다(GDD 6번).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UStaticMesh> FoodMesh;
};

// 소 데이터 테이블(DT_Cows)의 한 행. 계열마다 한 행을 둔다.
USTRUCT(BlueprintType)
struct FELB_CowRow : public FTableRowBase
{
	GENERATED_BODY()

	// 이 소가 대표하는 계열.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	EELB_CowCategory Category = EELB_CowCategory::Dairy;

	// 결과에 보이는 소 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText CowName;

	// 결과에 보이는 나라·지역 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText Country;

	// 결과 카드의 한 줄 코멘트.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText Comment;

	// 남성일 때 대신 쓰는 코멘트. 비어 있으면 Comment를 쓴다(GDD 7번 예: 젖 안 나오는 젖소).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cow")
	FText MaleComment;

	// 기본 소 메시의 털·가죽 슬롯에 입히는 색·무늬 머티리얼.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<UMaterialInterface> CoatMaterial;

	// 기본 소 메시에 추가로 붙이는 품종 파츠(귀, 뿔, 혹, 긴 털 등) 정적 메시 목록.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<TSoftObjectPtr<UStaticMesh>> PartMeshes;

	// 소 전체 크기 배율(예: 거대한 품종은 1보다 크게).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.5", ClampMax = "2.5"))
	float BodyScale = 1.0f;
};

// 식후 경과 시간이 MaxSecondsAfterMeal 미만일 때 적용하는 눕기 배율 한 구간.
USTRUCT()
struct FELB_LieDownTier
{
	GENERATED_BODY()

	FELB_LieDownTier() = default;

	FELB_LieDownTier(float InMaxSecondsAfterMeal, float InMultiplier)
		: MaxSecondsAfterMeal(InMaxSecondsAfterMeal)
		, Multiplier(InMultiplier)
	{
	}

	// 이 구간이 끝나는 식후 경과 시간(초).
	UPROPERTY(EditAnywhere, Category = "Meal")
	float MaxSecondsAfterMeal = 0.0f;

	// 이 구간에 누웠을 때 확정되는 배율.
	UPROPERTY(EditAnywhere, Category = "Meal")
	float Multiplier = 1.0f;
};

// 소력이 기준에 닿을 때마다 돋아나는 중립 소 부위. 어떤 소에서도 나올 수 있는 모양이라 결과를 드러내지 않는다(GDD 6번).
UENUM(BlueprintType)
enum class EELB_CowPart : uint8
{
	Ears,
	Tail,
	Horns,
	Nose
};

// 화면 언어. 설정에서 바꾸고 저장한다.
UENUM(BlueprintType)
enum class EELB_Language : uint8
{
	Korean,
	English
};

// 별자리 12개. 경계 날짜는 DT_Zodiacs에 둔다.
UENUM(BlueprintType)
enum class EELB_ZodiacSign : uint8
{
	Aries,
	Taurus,
	Gemini,
	Cancer,
	Leo,
	Virgo,
	Libra,
	Scorpio,
	Sagittarius,
	Capricorn,
	Aquarius,
	Pisces
};

// 띠 12개. 쥐띠부터 12년마다 돈다.
UENUM(BlueprintType)
enum class EELB_ChineseZodiac : uint8
{
	Rat,
	Ox,
	Tiger,
	Rabbit,
	Dragon,
	Snake,
	Horse,
	Goat,
	Monkey,
	Rooster,
	Dog,
	Pig
};

// 띠가 바뀌는 날의 기준.
UENUM(BlueprintType)
enum class EELB_ZodiacYearBasis : uint8
{
	SolarYear,		// 양력 1월 1일부터 새 띠
	LunarNewYear	// 그해 음력 설날부터 새 띠
};

// 성별. 결과 이름과 연출에만 쓰고 저장하지 않는다(GDD 7번).
UENUM(BlueprintType)
enum class EELB_Gender : uint8
{
	Female,
	Male
};

// 별자리 데이터 테이블(DT_Zodiacs)의 한 행. 시작 날짜부터 다음 별자리 시작 전날까지가 이 별자리다.
USTRUCT(BlueprintType)
struct FELB_ZodiacRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zodiac")
	EELB_ZodiacSign Sign = EELB_ZodiacSign::Aries;

	// 이 별자리가 시작하는 양력 월.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zodiac", meta = (ClampMin = "1", ClampMax = "12"))
	int32 StartMonth = 1;

	// 이 별자리가 시작하는 양력 일.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zodiac", meta = (ClampMin = "1", ClampMax = "31"))
	int32 StartDay = 1;

	// 오늘의 운세로 알려 주는 행운 계열. 이 계열 태그 점수에 행운 보정이 붙는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zodiac")
	EELB_CowCategory LuckyCategory = EELB_CowCategory::Dairy;

	// 화면에 보이는 별자리 이름.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zodiac")
	FText DisplayName;
};

// 설날 날짜표(DT_LunarNewYear)의 한 행. 행 이름은 연도다.
USTRUCT(BlueprintType)
struct FELB_LunarNewYearRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunar New Year")
	int32 Year = 2000;

	// 그해 설날의 양력 월.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunar New Year", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Month = 1;

	// 그해 설날의 양력 일.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lunar New Year", meta = (ClampMin = "1", ClampMax = "31"))
	int32 Day = 1;
};

// 판 시작에 입력하는 프로필. 그 판 동안만 쓰고 저장하지 않는다.
USTRUCT(BlueprintType)
struct FELB_PlayerProfile
{
	GENERATED_BODY()

	// 양력 생년.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "1920", ClampMax = "2026"))
	int32 BirthYear = 2000;

	// 양력 생월.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "1", ClampMax = "12"))
	int32 BirthMonth = 1;

	// 양력 생일.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile", meta = (ClampMin = "1", ClampMax = "31"))
	int32 BirthDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
	EELB_Gender Gender = EELB_Gender::Female;

	// 띠 계산 기준.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Profile")
	EELB_ZodiacYearBasis YearBasis = EELB_ZodiacYearBasis::SolarYear;
};

// 만 나이가 MaxAge 이하일 때 눕기 배율 구간의 초에 곱하는 나이 계수 한 구간.
USTRUCT()
struct FELB_AgeTier
{
	GENERATED_BODY()

	FELB_AgeTier() = default;

	FELB_AgeTier(int32 InMaxAge, float InTimeScale)
		: MaxAge(InMaxAge)
		, TimeScale(InTimeScale)
	{
	}

	// 이 구간에 드는 최대 만 나이.
	UPROPERTY(EditAnywhere, Category = "Profile")
	int32 MaxAge = 0;

	// 배율 구간의 초와 식후 최대 시간에 곱하는 값. 젊을수록 작아서 더 빨리 누워야 한다.
	UPROPERTY(EditAnywhere, Category = "Profile")
	float TimeScale = 1.0f;
};
