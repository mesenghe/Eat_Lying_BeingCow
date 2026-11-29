#include "ELB_GameMode.h"

#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "ELB_AudioComponent.h"
#include "ELB_DiningTable.h"
#include "ELB_PlayerCharacter.h"
#include "ELB_RoomLightingComponent.h"
#include "ELB_RoomObject.h"
#include "ELB_MealPicker.h"
#include "ELB_SaveGame.h"
#include "ELB_SaveSubsystem.h"
#include "ELB_TransformComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "UI/ELB_HUD.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"

namespace
{
#if !UE_BUILD_SHIPPING
	// 확인용 설정: N이면 N번째 끼니가 시작될 때 게임 화면 스크린샷을 Saved/Screenshots에 남긴다.
	TAutoConsoleVariable<int32> CVarShotAtMeal(TEXT("ELB.ShotAtMeal"), 0,
		TEXT("확인용: N이면 N번째 끼니가 시작될 때 게임 화면(UI 포함) 스크린샷을 남긴다."));

	// 확인용 설정: ELB.ShotAtMeal 스크린샷을 끼니 시작 뒤 몇 초에 찍을지.
	TAutoConsoleVariable<float> CVarShotDelay(TEXT("ELB.ShotDelay"), 0.3f,
		TEXT("확인용: ELB.ShotAtMeal 스크린샷을 끼니 시작 뒤 몇 초에 찍을지(게임 시간)."));
#endif

	// 로그용 한국어 끼니 이름. 화면의 끼니 이름은 플레이 HUD가 문구 테이블에서 가져온다.
	const TCHAR* const MealNamesKorean[] = { TEXT("아침"), TEXT("점심"), TEXT("저녁") };

	// 계열 이름을 로그·화면용 문자열로 바꾼다. enum에 적은 이름(Korea 등)을 그대로 쓴다.
	FString GetCategoryName(EELB_CowCategory Category)
	{
		return StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category));
	}

	// UENUM 값을 enum에 적은 영어 이름(Aries, Ox 등)으로 바꾼다.
	template <typename TEnum>
	FString GetEnumName(TEnum Value)
	{
		return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value));
	}

	// 데이터 테이블이 지정되어 있고 행 구조가 맞는지 확인한다.
	bool IsTableValid(const UDataTable* Table, const UScriptStruct* RowStruct)
	{
		return Table != nullptr && Table->GetRowStruct() == RowStruct;
	}
}

// 끼니 타이머가 매 프레임 흘러야 하므로 Tick을 켠다. 배율 구간과 나이 계수는 GDD의 시작값이다.
AELB_GameMode::AELB_GameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = AELB_HUD::StaticClass();
	TransformComponent = CreateDefaultSubobject<UELB_TransformComponent>(TEXT("TransformComponent"));
	RoomLightingComponent = CreateDefaultSubobject<UELB_RoomLightingComponent>(TEXT("RoomLightingComponent"));
	AudioComponent = CreateDefaultSubobject<UELB_AudioComponent>(TEXT("AudioComponent"));

	LieDownTiers.Add(FELB_LieDownTier(2.0f, 2.0f));
	LieDownTiers.Add(FELB_LieDownTier(5.0f, 1.5f));
	LieDownTiers.Add(FELB_LieDownTier(10.0f, 0.5f));

	AgeTiers.Add(FELB_AgeTier(19, 0.8f));
	AgeTiers.Add(FELB_AgeTier(39, 1.0f));
	AgeTiers.Add(FELB_AgeTier(59, 1.2f));

	CowPartThresholds = { 40.0f, 80.0f, 120.0f, 160.0f };
}

// 데이터 테이블과 맵의 식탁이 모두 준비되어야 끼니를 진행할 수 있다.
void AELB_GameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!ValidateDataTables())
	{
		return;
	}

	for (TActorIterator<AELB_DiningTable> It(GetWorld()); It; ++It)
	{
		if (DiningTable == nullptr)
		{
			DiningTable = *It;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: 식탁이 여러 개입니다. %s만 사용합니다."), *GetName(), *DiningTable->GetName());
			break;
		}
	}

	if (DiningTable == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 맵에 ELB_DiningTable을 부모로 하는 식탁이 없어 끼니를 시작할 수 없습니다."), *GetName());
		return;
	}

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const UELB_SaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UELB_SaveSubsystem>())
		{
			UE_LOG(LogTemp, Log, TEXT("%s: 도감 기록을 불러왔습니다: %d개 발견 (%s), 언어 %s"), *GetName(),
				SaveSubsystem->GetDiscoveredCount(), *SaveSubsystem->DescribeRecords(), *GetEnumName(SaveSubsystem->GetLanguage()));
		}
	}

	bReadyToRun = true;

#if !UE_BUILD_SHIPPING
	AutoPlayCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.AutoPlay"),
		TEXT("확인용 자동 진행. 예: ELB.AutoPlay Korea (한국 태그 음식 우선, 바로 눕기) / ELB.AutoPlay Any / ELB.AutoPlay Off. 판이 시작 전이면 임시 프로필로 시작한다. 뒤에 1985-02-20 Lunar Male처럼 프로필을 줄 수 있다."),
		FConsoleCommandWithArgsDelegate::CreateUObject(this, &AELB_GameMode::HandleAutoPlayCommand));
#endif
}

void AELB_GameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AutoPlayCommand != nullptr)
	{
		IConsoleManager::Get().UnregisterConsoleObject(AutoPlayCommand);
		AutoPlayCommand = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AELB_GameMode::HandleAutoPlayCommand(const TArray<FString>& Args)
{
	const FString Mode = Args.IsEmpty() ? TEXT("Any") : Args[0];
	if (Mode == TEXT("Off"))
	{
		bAutoPlay = false;
		UE_LOG(LogTemp, Log, TEXT("%s: 자동 진행을 끕니다."), *GetName());
		return;
	}

	const int64 Value = StaticEnum<EELB_CowCategory>()->GetValueByNameString(Mode);
	AutoPlayCategory = Value != INDEX_NONE ? TOptional<EELB_CowCategory>(static_cast<EELB_CowCategory>(Value)) : TOptional<EELB_CowCategory>();
	bAutoPlay = true;
	UE_LOG(LogTemp, Log, TEXT("%s: 자동 진행을 켭니다(우선 계열 %s)."), *GetName(), AutoPlayCategory.IsSet() ? *Mode : TEXT("없음"));

	// 뒤따르는 인자로 임시 프로필 대신 쓸 값을 받는다: 날짜(YYYY-MM-DD), Solar|Lunar, Female|Male.
	FELB_PlayerProfile Profile = TemporaryProfile;
	for (int32 Index = 1; Index < Args.Num(); ++Index)
	{
		TArray<FString> DateParts;
		if (Args[Index].ParseIntoArray(DateParts, TEXT("-")) == 3)
		{
			Profile.BirthYear = FCString::Atoi(*DateParts[0]);
			Profile.BirthMonth = FCString::Atoi(*DateParts[1]);
			Profile.BirthDay = FCString::Atoi(*DateParts[2]);
		}
		else if (Args[Index] == TEXT("Lunar") || Args[Index] == TEXT("Solar"))
		{
			Profile.YearBasis = Args[Index] == TEXT("Lunar") ? EELB_ZodiacYearBasis::LunarNewYear : EELB_ZodiacYearBasis::SolarYear;
		}
		else if (Args[Index] == TEXT("Male") || Args[Index] == TEXT("Female"))
		{
			Profile.Gender = Args[Index] == TEXT("Male") ? EELB_Gender::Male : EELB_Gender::Female;
		}
	}

	// 판 시작은 HUD를 거쳐야 플레이 HUD와 결과 카드가 함께 연결된다.
	if (Phase == EMealPhase::NotStarted)
	{
		const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
		if (AELB_HUD* Hud = PlayerController != nullptr ? PlayerController->GetHUD<AELB_HUD>() : nullptr)
		{
			Hud->StartRun(Profile);
		}
		else
		{
			StartRun(Profile);
		}
	}
}

// 한 프레임에 한 가지 행동만 한다. 클릭과 같은 TryPickFood·TryLieDown 경로를 쓴다.
void AELB_GameMode::TickAutoPlay()
{
	if (Phase == EMealPhase::Table && DiningTable != nullptr)
	{
		const TArray<int32> Pickable = GetPickableSlots();
		int32 Choice = Pickable.IsEmpty() ? INDEX_NONE : Pickable[0];
		for (const int32 SlotIndex : Pickable)
		{
			const FELB_FoodRow* Food = FindFood(ServedFoodRowNames[SlotIndex]);
			if (AutoPlayCategory.IsSet() && Food != nullptr && Food->Tags.Contains(AutoPlayCategory.GetValue()))
			{
				Choice = SlotIndex;
				break;
			}
		}
		if (Choice != INDEX_NONE)
		{
			TryPickFood(*DiningTable, Choice);
		}
	}
	else if (Phase == EMealPhase::AfterMeal)
	{
		// 클릭과 같은 순서로 처리한다: 플레이어 컨트롤러로 가구까지 걸어가게 하고, 캐릭터에 가구를 알려 준 뒤 눕기를 확정한다.
		// 침대와 소파를 끼니마다 번갈아 고른다.
		TArray<AELB_RoomObject*> LieObjects;
		for (TActorIterator<AELB_RoomObject> It(GetWorld()); It; ++It)
		{
			if (It->CanLieDown())
			{
				LieObjects.Add(*It);
			}
		}
		LieObjects.Sort([](const AELB_RoomObject& A, const AELB_RoomObject& B) { return A.GetName() < B.GetName(); });

		APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
		if (!LieObjects.IsEmpty() && PlayerController != nullptr)
		{
			AELB_RoomObject* Target = LieObjects[MealIndex % LieObjects.Num()];
			if (AELB_PlayerCharacter* Character = Cast<AELB_PlayerCharacter>(PlayerController->GetPawn()))
			{
				Character->SetLieTarget(Target);
			}
			UAIBlueprintHelperLibrary::SimpleMoveToLocation(PlayerController, Target->GetArrivalLocation());
		}
		TryLieDown();
	}
}

// 화면 흐름(타이틀 → 프로필 → 운세)이 끝나면 HUD가 부른다.
bool AELB_GameMode::StartRun(const FELB_PlayerProfile& Profile)
{
	if (!bReadyToRun || Phase != EMealPhase::NotStarted)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 판을 시작할 수 없습니다(준비 %s, 이미 시작 %s)."), *GetName(),
			bReadyToRun ? TEXT("됨") : TEXT("안 됨"), Phase != EMealPhase::NotStarted ? TEXT("예") : TEXT("아니오"));
		return false;
	}

	ActiveProfile = Profile;
	ApplyProfile(Profile);
	PrepareFoodPicking();
	CategoryScores.Reset();
	MealHistory.Reset(DayCount * MealsPerDay);
	CowPartStage = 0;
	bPlayerLaidDown = false;
	bCowPartUpdatedThisLying = false;
	LyingWaitSeconds = 0.0f;
	StartMeal(0);
	return true;
}

bool AELB_GameMode::EvaluateProfile(const FELB_PlayerProfile& Profile, FELB_ProfileResult& OutResult) const
{
	return bReadyToRun && ELB_ProfileCalc::Evaluate(Profile, *ZodiacTable, *LunarNewYearTable, AgeTiers, OverAgeTimeScale, FDateTime::Today(), OutResult);
}

// 판마다 다른 출제가 나오도록 새 씨앗으로 난수를 초기화한다. 계열이 많아도 먹은 음식이 결과로 이어지게 판마다 일부 계열만 쓴다.
void AELB_GameMode::PrepareFoodPicking()
{
	FoodRandom.Initialize(FMath::Rand());
	const TSet<EELB_CowCategory> RunCategories = ELB_MealPicker::PickRunCategories(RunCategoryCount, ScoreBonus.LuckyCategory, FoodRandom);

	RunFoodRowNames.Reset();
	RunFoodTags.Reset();
	for (const TPair<FName, uint8*>& RowPair : FoodTable->GetRowMap())
	{
		const FELB_FoodRow* Food = reinterpret_cast<const FELB_FoodRow*>(RowPair.Value);
		if (Food != nullptr && ELB_MealPicker::IsFoodInRun(Food->Tags, RunCategories))
		{
			RunFoodRowNames.Add(RowPair.Key);
			RunFoodTags.Add(Food->Tags);
		}
	}

	TArray<FString> CategoryNames;
	for (const EELB_CowCategory Category : RunCategories)
	{
		CategoryNames.Add(GetCategoryName(Category));
	}
	UE_LOG(LogTemp, Log, TEXT("%s: 이번 판 계열 %d개: %s / 음식 %d종"), *GetName(), CategoryNames.Num(), *FString::Join(CategoryNames, TEXT(", ")), RunFoodRowNames.Num());

	RecordChange = EELB_DexRecordChange::None;
	ImmediateMealCount = 0;
}

// 테이블 지정 누락이나 다른 행 구조의 테이블을 잘못 고른 경우를 시작할 때 바로 알린다.
bool AELB_GameMode::ValidateDataTables() const
{
	const struct
	{
		const UDataTable* Table;
		const UScriptStruct* RowStruct;
		const TCHAR* Label;
	} Checks[] = {
		{ FoodTable, FELB_FoodRow::StaticStruct(), TEXT("Food Table") },
		{ CowTable, FELB_CowRow::StaticStruct(), TEXT("Cow Table") },
		{ ZodiacTable, FELB_ZodiacRow::StaticStruct(), TEXT("Zodiac Table") },
		{ LunarNewYearTable, FELB_LunarNewYearRow::StaticStruct(), TEXT("Lunar New Year Table") },
	};

	for (const auto& Check : Checks)
	{
		if (!IsTableValid(Check.Table, Check.RowStruct))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: %s이(가) 비어 있거나 행 구조가 %s가 아니어서 끼니를 시작할 수 없습니다."),
				*GetName(), Check.Label, *Check.RowStruct->GetName());
			return false;
		}
	}

	return true;
}

// 생년월일이 날짜로 맞지 않으면 보정 없이(나이 계수 1.0) 진행해 끼니 확인은 계속할 수 있게 한다.
void AELB_GameMode::ApplyProfile(const FELB_PlayerProfile& Profile)
{
	const bool bValid = EvaluateProfile(Profile, ProfileResult);

	ScoreBonus = FELB_ScoreBonus();
	if (bValid)
	{
		ScoreBonus.LuckyCategory = ProfileResult.LuckyCategory;
		ScoreBonus.LuckyMultiplier = LuckyCategoryMultiplier;
		ScoreBonus.GlobalMultiplier = ProfileResult.ChineseZodiac == EELB_ChineseZodiac::Ox ? OxYearMultiplier : 1.0f;
	}
	else
	{
		ProfileResult = FELB_ProfileResult();
		UE_LOG(LogTemp, Warning, TEXT("%s: 프로필의 생년월일 %d-%02d-%02d이(가) 없는 날짜라 프로필 보정 없이 진행합니다."),
			*GetName(), Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay);
	}

	EffectiveLieDownTiers = ELB_ProfileCalc::ScaleLieDownTiers(LieDownTiers, ProfileResult.AgeTimeScale);
	EffectiveAfterMealTimeLimit = AfterMealTimeLimit * ProfileResult.AgeTimeScale;

	if (ProfileResult.bUsedSolarYearFallback)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 설날 날짜표에 %d년이 없어 양력 연도 기준으로 띠를 계산했습니다."), *GetName(), Profile.BirthYear);
	}

	UE_LOG(LogTemp, Log, TEXT("%s: 프로필: 생년월일 %d-%02d-%02d, 성별 %s, 띠 기준 %s / 별자리 %s, 행운 계열 %s, 띠 %s%s / 만 %d세, 나이 계수 x%.1f (식후 최대 %.1f초)"),
		*GetName(), Profile.BirthYear, Profile.BirthMonth, Profile.BirthDay, *GetEnumName(Profile.Gender), *GetEnumName(Profile.YearBasis),
		*GetEnumName(ProfileResult.ZodiacSign), ProfileResult.LuckyCategory.IsSet() ? *GetCategoryName(ProfileResult.LuckyCategory.GetValue()) : TEXT("없음"),
		*GetEnumName(ProfileResult.ChineseZodiac), ScoreBonus.GlobalMultiplier > 1.0f ? TEXT(" (소띠 보정)") : TEXT(""),
		ProfileResult.Age, ProfileResult.AgeTimeScale, EffectiveAfterMealTimeLimit);
}

// 단계마다 제한 시간이 지나면 다음 단계로 넘긴다.
void AELB_GameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bAutoPlay)
	{
		TickAutoPlay();
	}

	// 화면 흐름 중에는 끼니 시간도 흐르지 않고 임시 표시도 하지 않는다.
	if (Phase == EMealPhase::NotStarted)
	{
		return;
	}

	if (Phase != EMealPhase::Finished)
	{
		PhaseElapsedSeconds += DeltaSeconds;
	}

	switch (Phase)
	{
	case EMealPhase::NotStarted:
		break;

	case EMealPhase::Table:
		TickTable(DeltaSeconds);
		break;

	case EMealPhase::AfterMeal:
		if (PhaseElapsedSeconds >= EffectiveAfterMealTimeLimit)
		{
			FinishMeal(HoldOutMultiplier, true, false);
		}
		break;

	case EMealPhase::Lying:
		// 캐릭터가 가구까지 걸어가 실제로 누운 뒤부터 빨리감기 시간과 소 부위 발현 대기를 센다. 너무 오래 걸리면 기다리지 않는다.
		if (!bPlayerLaidDown && LyingWaitSeconds < MaxWaitForLyingDown)
		{
			LyingWaitSeconds += DeltaSeconds;
			PhaseElapsedSeconds = 0.0f;
		}
		else
		{
			const float GrowTriggerTime = FMath::Min(CowPartGrowDelayAfterLying, LyingFastForwardTime);
			if (!bCowPartUpdatedThisLying && PhaseElapsedSeconds >= GrowTriggerTime)
			{
				bCowPartUpdatedThisLying = true;
				UpdateCowPartStage();
			}
			if (PhaseElapsedSeconds >= LyingFastForwardTime)
			{
				StartMeal(MealIndex + 1);
			}
		}
		break;

	case EMealPhase::Finished:
		break;
	}

}

// 고르는 시간은 제한하지 않는다. 고른 뒤 식탁까지 가지 못할 때만 기다리는 시간에 한도를 둔다.
void AELB_GameMode::TickTable(float DeltaSeconds)
{
	SecondsSinceEaten += DeltaSeconds;
	EatWaitSeconds = MealOrder.HasPending() ? EatWaitSeconds + DeltaSeconds : 0.0f;
	if (EatWaitSeconds >= MaxWaitForEating)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: [%s] 캐릭터가 %.1f초 안에 식탁에서 먹지 못해 고른 음식을 바로 먹은 것으로 처리합니다."), *GetName(), *GetMealLabel(), MaxWaitForEating);
		while (MealOrder.HasPending() && Phase == EMealPhase::Table)
		{
			NotifyFoodEaten(MealOrder.GetNextSlot());
		}
	}
}

// 다른 식탁이나 이미 먹은 자리, 식탁 단계가 아닐 때의 클릭은 무시한다.
bool AELB_GameMode::TryPickFood(AELB_DiningTable& Table, int32 SlotIndex)
{
	if (Phase != EMealPhase::Table || &Table != DiningTable || !Table.IsFoodServed(SlotIndex))
	{
		return false;
	}
	return PickFood(SlotIndex);
}

int32 AELB_GameMode::GetNextFoodSlotToEat() const
{
	return Phase == EMealPhase::Table ? MealOrder.GetNextSlot() : INDEX_NONE;
}

// 걷는 시간이 불리하지 않도록 클릭한 순간의 경과 시간으로 배율을 확정한다.
bool AELB_GameMode::TryLieDown()
{
	// 고른 음식을 먹기 전에는 눕지 않는다. 안 먹었거나 한 개만 먹었으면 먹은 만큼만 반영하고 "즉시" 끼니로 세지 않는다.
	if (Phase == EMealPhase::Table && !MealOrder.HasPending())
	{
		const float Multiplier = EatenFoodRowNames.IsEmpty() ? 0.0f : ELB_CowJudge::GetLieDownMultiplier(EffectiveLieDownTiers, HoldOutMultiplier, SecondsSinceEaten);
		FinishMeal(Multiplier, false, false);
		return true;
	}

	if (Phase != EMealPhase::AfterMeal)
	{
		return false;
	}

	const bool bImmediate = !EffectiveLieDownTiers.IsEmpty() && PhaseElapsedSeconds < EffectiveLieDownTiers[0].MaxSecondsAfterMeal;
	FinishMeal(ELB_CowJudge::GetLieDownMultiplier(EffectiveLieDownTiers, HoldOutMultiplier, PhaseElapsedSeconds), false, bImmediate);
	return true;
}

// 끼니 번호를 바꾸고 음식을 새로 뽑아 올린다. 9끼가 지나면 식탁을 비우고 판정한다.
void AELB_GameMode::StartMeal(int32 NewMealIndex)
{
	MealIndex = NewMealIndex;
	PhaseElapsedSeconds = 0.0f;
	EatenFoodRowNames.Reset();
	MealOrder.Reset(FoodsPerMeal);
	EatWaitSeconds = 0.0f;
	SecondsSinceEaten = 0.0f;

	if (MealIndex >= DayCount * MealsPerDay)
	{
		Phase = EMealPhase::Finished;
		ServedFoodRowNames.Reset();
		DiningTable->ClearAllFoods();
		JudgeFinalResult();
		return;
	}

	Phase = EMealPhase::Table;
	OnMealStarted.Broadcast();
	PickFoodsForMeal();
	TArray<const FELB_FoodRow*> PickedFoodRows;
	PickedFoodRows.Reserve(ServedFoodRowNames.Num());
	for (const FName FoodRowName : ServedFoodRowNames)
	{
		PickedFoodRows.Add(FindFood(FoodRowName));
	}
	DiningTable->ServeFoods(PickedFoodRows);

	TArray<FString> FoodNames;
	for (const FName FoodRowName : ServedFoodRowNames)
	{
		FoodNames.Add(GetFoodDisplayName(FoodRowName));
	}
	UE_LOG(LogTemp, Log, TEXT("%s: [%s] 끼니를 시작합니다. 음식: %s"), *GetName(), *GetMealLabel(), *FString::Join(FoodNames, TEXT(", ")));

#if !UE_BUILD_SHIPPING
	// 확인용: 정한 끼니가 시작되면 플레이 HUD가 그려진 뒤 엔진이 게임 화면(UI 포함)만 스크린샷으로 남긴다.
	if (CVarShotAtMeal.GetValueOnGameThread() == MealIndex + 1)
	{
		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateLambda([]() { FScreenshotRequest::RequestScreenshot(true); }), FMath::Max(0.05f, CVarShotDelay.GetValueOnGameThread()), false);
	}
#endif
}

// 한 끼니 안에서는 겹치지 않게 서로 다른 계열로 고른다.
void AELB_GameMode::PickFoodsForMeal()
{
	const int32 SlotCount = DiningTable->GetFoodSlotCount();
	if (RunFoodRowNames.Num() < SlotCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 음식 데이터가 %d개뿐이라 식탁 자리를 다 채울 수 없습니다."), *GetName(), RunFoodRowNames.Num());
	}

	const TArray<int32> PickedIndices = ELB_MealPicker::PickFoods(RunFoodTags, SlotCount, FoodRandom);

	ServedFoodRowNames.Reset();
	for (const int32 FoodIndex : PickedIndices)
	{
		ServedFoodRowNames.Add(RunFoodRowNames[FoodIndex]);
	}
}

bool AELB_GameMode::PickFood(int32 SlotIndex)
{
	if (!ServedFoodRowNames.IsValidIndex(SlotIndex) || !MealOrder.TryPick(SlotIndex))
	{
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("%s: [%s] %s을(를) 골랐습니다 (%d/%d)"),
		*GetName(), *GetMealLabel(), *GetFoodDisplayName(ServedFoodRowNames[SlotIndex]),
		MealOrder.GetPickedCount(), FoodsPerMeal);
	OnFoodPicked.Broadcast();
	return true;
}

void AELB_GameMode::NotifyFoodEaten(int32 SlotIndex)
{
	if (Phase != EMealPhase::Table || !MealOrder.MarkEaten(SlotIndex))
	{
		return;
	}

	EatWaitSeconds = 0.0f;
	SecondsSinceEaten = 0.0f;
	const FName FoodRowName = ServedFoodRowNames[SlotIndex];
	EatenFoodRowNames.Add(FoodRowName);
	MealHistory.AddFood(MealIndex, FoodRowName);
	DiningTable->RemoveFood(SlotIndex);
	OnFoodEaten.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("%s: [%s] %s을(를) 먹었습니다 (%d/%d)"),
		*GetName(), *GetMealLabel(), *GetFoodDisplayName(FoodRowName), EatenFoodRowNames.Num(), FoodsPerMeal);
	StartAfterMealIfFinished();
}

// 두 번째 음식을 다 먹은 순간부터 식후 타이머를 센다.
void AELB_GameMode::StartAfterMealIfFinished()
{
	if (MealOrder.IsFinished())
	{
		Phase = EMealPhase::AfterMeal;
		PhaseElapsedSeconds = 0.0f;
	}
}

TArray<int32> AELB_GameMode::GetPickableSlots() const
{
	TArray<int32> Slots = DiningTable->GetServedFoodSlotIndices();
	Slots.RemoveAll([this](int32 SlotIndex) { return MealOrder.IsPicked(SlotIndex); });
	return Slots;
}

// 배율이 확정된 순간에 그 끼니 음식 전체의 점수를 프로필 보정과 함께 쌓는다. 버팀이면 누움 없이 바로 다음 끼니로 간다.
void AELB_GameMode::FinishMeal(float Multiplier, bool bHeldOut, bool bImmediate)
{
	ImmediateMealCount += bImmediate ? 1 : 0;
	MealHistory.FinishMeal(MealIndex);

	FELB_CategoryScores MealScores;
	TArray<FString> FoodNames;
	for (const FName FoodRowName : EatenFoodRowNames)
	{
		FoodNames.Add(GetFoodDisplayName(FoodRowName));
		if (const FELB_FoodRow* Food = FindFood(FoodRowName))
		{
			ELB_CowJudge::AddFoodScore(MealScores, Food->Tags, Food->BaseScore, Multiplier, ScoreBonus);
		}
	}

	for (const TPair<EELB_CowCategory, float>& MealScore : MealScores)
	{
		CategoryScores.FindOrAdd(MealScore.Key) += MealScore.Value;
	}

	UE_LOG(LogTemp, Log, TEXT("%s: [%s] 끼니 종료. 먹은 음식: %s / %s x%.1f (식후 %.1f초) / 획득 점수: %s"),
		*GetName(), *GetMealLabel(), FoodNames.IsEmpty() ? TEXT("없음") : *FString::Join(FoodNames, TEXT(", ")),
		bHeldOut ? TEXT("버팀") : TEXT("눕기 배율"), Multiplier, PhaseElapsedSeconds,
		*ELB_RunSummary::FormatCategoryScores(MealScores, false));

	// 소 부위는 가구로 걸어가는 동안 미리 돋아나지 않고, 실제로 침대·소파에 누운 뒤에 발현한다(버팀 끼니도 다음 누움까지 보류).
	if (bHeldOut)
	{
		StartMeal(MealIndex + 1);
		return;
	}

	Phase = EMealPhase::Lying;
	PhaseElapsedSeconds = 0.0f;
	bPlayerLaidDown = false;
	bCowPartUpdatedThisLying = false;
	LyingWaitSeconds = 0.0f;
	OnLieDownConfirmed.Broadcast();
}

// 캐릭터가 가구 위에 실제로 누웠을 때 불린다. 지연 시간이 0이면 바로 부위를 갱신하고, 아니면 누운 뒤 짧은 대기 후 Tick에서 갱신한다.
void AELB_GameMode::NotifyPlayerLaidDown()
{
	if (Phase == EMealPhase::Lying && !bPlayerLaidDown)
	{
		bPlayerLaidDown = true;
		PhaseElapsedSeconds = 0.0f;
		OnPlayerLaidDown.Broadcast();
		if (!bCowPartUpdatedThisLying && CowPartGrowDelayAfterLying <= 0.0f)
		{
			bCowPartUpdatedThisLying = true;
			UpdateCowPartStage();
		}
	}
}

// 판정 기준값은 Blueprint에서 조정한 값을 쓴다.
void AELB_GameMode::JudgeFinalResult()
{
	// 끝까지 버텨서 누움 단계를 거치지 못했더라도 9끼 종료 전에는 누적 소력 기준 부위 단계를 맞춘다.
	UpdateCowPartStage();

	FELB_JudgeThresholds Thresholds;
	Thresholds.HalfCowMinPower = HalfCowMinPower;
	Thresholds.CowMinPower = CowMinPower;
	Thresholds.HybridGapRatio = HybridGapRatio;
	Thresholds.GoldenMinPurity = GoldenMinPurity;

	FELB_GoldenCheck Golden;
	Golden.bOxYear = ProfileResult.ChineseZodiac == EELB_ChineseZodiac::Ox;
	Golden.bAllMealsImmediate = ImmediateMealCount >= DayCount * MealsPerDay;

	FinalResult = ELB_CowJudge::Judge(CategoryScores, Thresholds, Golden);

	const TArray<FELB_CowRow> CowRows = GetCowRows();
	const FString ResultDisplayName = ELB_RunSummary::GetResultDisplayText(CowRows, FinalResult).ToString();

	UE_LOG(LogTemp, Log, TEXT("%s: 황금소 조건: 소띠 %s, 즉시 누운 끼니 %d/%d, 순도 %.0f%%(기준 %.0f%%), 2위 계열 %s"),
		*GetName(), Golden.bOxYear ? TEXT("예") : TEXT("아니오"), ImmediateMealCount, DayCount * MealsPerDay, FinalResult.PurityPercent, GoldenMinPurity,
		*GetCategoryName(FinalResult.SecondCategory));

	UE_LOG(LogTemp, Log, TEXT("%s: %d끼가 모두 끝났습니다. 계열 점수: %s"),
		*GetName(), DayCount * MealsPerDay, *ELB_RunSummary::FormatCategoryScores(CategoryScores, true));
	UE_LOG(LogTemp, Log, TEXT("%s: 판정 결과: %s / 소력 %.1f / 1위 계열 %s / 순도 %.0f%%"),
		*GetName(), *ResultDisplayName, FinalResult.CowPower, *GetCategoryName(FinalResult.TopCategory), FinalResult.PurityPercent);
	UE_LOG(LogTemp, Log, TEXT("%s: 판정에 쓴 프로필: 별자리 %s, 띠 %s, 행운 계열 %s, 만 %d세, 나이 계수 x%.1f"),
		*GetName(), *GetEnumName(ProfileResult.ZodiacSign), *GetEnumName(ProfileResult.ChineseZodiac),
		ProfileResult.LuckyCategory.IsSet() ? *GetCategoryName(ProfileResult.LuckyCategory.GetValue()) : TEXT("없음"),
		ProfileResult.Age, ProfileResult.AgeTimeScale);

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UELB_SaveSubsystem* SaveSubsystem = GameInstance->GetSubsystem<UELB_SaveSubsystem>())
		{
			RecordChange = SaveSubsystem->RecordJudgeResult(FinalResult);
			UE_LOG(LogTemp, Log, TEXT("%s: 도감 기록 %s: %s (최고 순도 %.0f%%) / 전체: %s"), *GetName(),
				RecordChange != EELB_DexRecordChange::None ? TEXT("갱신") : TEXT("유지"), *ELB_CowDex::GetResultKey(FinalResult).ToString(),
				SaveSubsystem->GetBestPurity(ELB_CowDex::GetResultKey(FinalResult)), *SaveSubsystem->DescribeRecords());
		}
	}

	OnRunFinished.Broadcast();
}

#if !UE_BUILD_SHIPPING
void AELB_GameMode::ApplyJudgeResultForTest(const FELB_JudgeResult& TestResult)
{
	Phase = EMealPhase::Finished;
	if (DiningTable != nullptr)
	{
		DiningTable->ClearAllFoods();
	}
	FinalResult = TestResult;

	// 확인용이라 도감에 저장하지 않고, 저장했다면 카드에 나올 내용만 맞춘다.
	const UELB_SaveSubsystem* SaveSubsystem = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UELB_SaveSubsystem>() : nullptr;
	if (SaveSubsystem != nullptr)
	{
		RecordChange = SaveSubsystem->PreviewRecordChange(FinalResult);
	}
}
#endif

// 한 끼니에 기준을 두 개 넘으면 부위가 두 개 돋아나므로, 부위마다 따로 이벤트를 부른다.
void AELB_GameMode::UpdateCowPartStage()
{
	const int32 PartCount = StaticEnum<EELB_CowPart>()->NumEnums() - 1;
	const int32 NewStage = FMath::Min(ELB_CowJudge::GetCowPartStage(CowPartThresholds, ELB_CowJudge::GetCowPower(CategoryScores)), PartCount);

	while (CowPartStage < NewStage)
	{
		const EELB_CowPart Part = static_cast<EELB_CowPart>(CowPartStage);
		++CowPartStage;
		UE_LOG(LogTemp, Log, TEXT("%s: 소 부위가 돋아났습니다: %s (%d/%d)"), *GetName(), *GetEnumName(Part), CowPartStage, PartCount);
		OnCowPartGrown.Broadcast(Part, CowPartStage);
	}
}

// 행 구조는 시작할 때 확인했으므로 행 이름으로 바로 찾는다.
const FELB_FoodRow* AELB_GameMode::FindFood(FName FoodRowName) const
{
	return FoodTable != nullptr ? FoodTable->FindRow<FELB_FoodRow>(FoodRowName, TEXT("AELB_GameMode::FindFood"), false) : nullptr;
}

const FELB_FoodRow* AELB_GameMode::GetServedFood(int32 SlotIndex, FName& OutRowName) const
{
	if (!ServedFoodRowNames.IsValidIndex(SlotIndex) || DiningTable == nullptr || !DiningTable->IsFoodServed(SlotIndex))
	{
		return nullptr;
	}
	OutRowName = ServedFoodRowNames[SlotIndex];
	return FindFood(OutRowName);
}

TArray<FName> AELB_GameMode::GetFoodRowNamesByCategory() const
{
	TArray<FName> RowNames = FoodTable != nullptr ? FoodTable->GetRowNames() : TArray<FName>();
	auto GetOrder = [this](FName RowName)
	{
		const FELB_FoodRow* Food = FindFood(RowName);
		return Food != nullptr && !Food->Tags.IsEmpty() ? static_cast<int32>(Food->Tags[0]) : MAX_int32;
	};
	RowNames.StableSort([&](const FName& A, const FName& B) { return GetOrder(A) < GetOrder(B); });
	return RowNames;
}

// 데이터에 이름이 비어 있으면 행 이름으로 대신한다.
FString AELB_GameMode::GetFoodDisplayName(FName FoodRowName) const
{
	const FELB_FoodRow* Food = FindFood(FoodRowName);
	return Food != nullptr && !Food->DisplayName.IsEmpty() ? Food->DisplayName.ToString() : FoodRowName.ToString();
}

// 끼니 번호를 "N일차 아침/점심/저녁"으로 바꾼다.
FString AELB_GameMode::GetMealLabel() const
{
	return FString::Printf(TEXT("%d일차 %s"), MealIndex / MealsPerDay + 1, MealNamesKorean[MealIndex % MealsPerDay]);
}

// 소 데이터 테이블의 행을 계열 순서대로 정렬해 돌려준다.
TArray<FELB_CowRow> AELB_GameMode::GetCowRows() const
{
	return ELB_RunSummary::GetSortedCowRows(CowTable);
}

// 계열의 소 이름과 나라를 지금 언어로 돌려준다.
FText AELB_GameMode::GetCowDisplayText(EELB_CowCategory Category) const
{
	return ELB_RunSummary::GetCowDisplayText(GetCowRows(), Category);
}

// 결과 카드에 표시할 판정 결과 요약을 돌려준다.
FELB_ResultSummary AELB_GameMode::GetResultSummary() const
{
	return ELB_RunSummary::MakeResultSummary(GetCowRows(), FinalResult, ActiveProfile.Gender, RecordChange);
}

// 플레이 HUD가 매 프레임 읽는 현재 끼니 상태를 돌려준다.
FELB_MealHudState AELB_GameMode::GetMealHudState() const
{
	using EPhase = FELB_MealHudState::EPhase;

	FELB_MealHudInput Input;
	Input.MealIndex = MealIndex;
	Input.MealCount = DayCount * MealsPerDay;
	Input.MealsPerDay = MealsPerDay;
	Input.MealOrder = &MealOrder;
	Input.FoodsPerMeal = FoodsPerMeal;
	Input.CowPartStage = CowPartStage;
	Input.PhaseElapsedSeconds = PhaseElapsedSeconds;
	Input.FoodTable = FoodTable;
	Input.DiningTable = DiningTable;
	Input.ServedFoodRowNames = &ServedFoodRowNames;

	switch (Phase)
	{
	case EMealPhase::NotStarted:
		Input.Phase = EPhase::NotStarted;
		break;
	case EMealPhase::Table:
		Input.Phase = MealOrder.IsFullyPicked() ? EPhase::Eating : EPhase::Table;
		break;
	case EMealPhase::AfterMeal:
		Input.Phase = EPhase::AfterMeal;
		Input.PhaseLimitSeconds = EffectiveAfterMealTimeLimit;
		Input.CurrentMultiplier = ELB_CowJudge::GetLieDownMultiplier(EffectiveLieDownTiers, HoldOutMultiplier, PhaseElapsedSeconds);
		break;
	case EMealPhase::Lying:
		Input.Phase = EPhase::Lying;
		Input.PhaseLimitSeconds = LyingFastForwardTime;
		break;
	case EMealPhase::Finished:
		Input.Phase = EPhase::Finished;
		break;
	}

	return ELB_RunSummary::MakeMealHudState(Input);
}