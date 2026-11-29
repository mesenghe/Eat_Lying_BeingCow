// 3일 × 3끼의 진행 순서와 끼니 안의 단계(식탁, 식후, 누움)를 관리하고, 끼니 음식 출제 호출과 점수 누적, 9끼 뒤 판정 호출을 맡는다. 판 시작에 프로필 보정을 정한다. 계산은 ELB_CowJudge·ELB_ProfileCalc·ELB_MealPicker가, HUD·결과 요약 조립은 ELB_RunSummary가 한다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_CowJudge.h"
#include "ELB_GameTypes.h"
#include "ELB_MealHistory.h"
#include "ELB_MealOrder.h"
#include "ELB_ProfileCalc.h"
#include "ELB_RunSummary.h"
#include "GameFramework/GameModeBase.h"
#include "ELB_GameMode.generated.h"

class AELB_DiningTable;
class AELB_DisplayCow;
class IConsoleObject;
class UDataTable;
class UELB_AudioComponent;
class UELB_RoomLightingComponent;
class UELB_SoundConfigDataAsset;
class UELB_TransformComponent;
class UFontFace;

// 중립 소 부위가 하나 돋아날 때 불린다. Part는 새로 돋아난 부위, Stage는 지금까지 돋아난 부위 수다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FELB_OnCowPartGrown, EELB_CowPart, Part, int32, Stage);

// BP_ELB_GameMode의 부모 클래스. 데이터 테이블, 시간 값, 배율 구간, 판정 기준값은 Blueprint의 Class Defaults에서 지정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	// 매 프레임 끼니 타이머를 진행하도록 Tick을 켜고 GDD 시작값으로 배율 구간을 채운다. 화면 흐름은 AELB_HUD가 맡는다.
	AELB_GameMode();

	// 프로필을 받아 한 판(9끼)을 시작한다. 이미 시작했거나 준비가 안 됐으면 false.
	bool StartRun(const FELB_PlayerProfile& Profile);

	// 도감에 보여 줄 소 데이터. 계열 순서대로 돌려준다.
	TArray<FELB_CowRow> GetCowRows() const;

	// 결과 소 외형을 보여 줄 때 스폰하는 표시용 소 Blueprint 클래스.
	TSubclassOf<AELB_DisplayCow> GetDisplayCowClass() const { return DisplayCowClass; }

	// 9끼 판정 결과를 돌려준다(변신 연출용).
	const FELB_JudgeResult& GetFinalJudgeResult() const { return FinalResult; }

	// 3일차 밤 변신 연출 컴포넌트를 돌려준다.
	UELB_TransformComponent* GetTransformComponent() const { return TransformComponent; }

	// 시간대 조명 전환 컴포넌트를 돌려준다.
	UELB_RoomLightingComponent* GetRoomLightingComponent() const { return RoomLightingComponent; }

	// 배경음악·효과음 재생 컴포넌트를 돌려준다.
	UELB_AudioComponent* GetAudioComponent() const { return AudioComponent; }

	// 에디터에서 지정한 사운드 데이터 에셋을 돌려준다.
	const UELB_SoundConfigDataAsset* GetSoundConfig() const { return SoundConfig; }

	// 현재 끼니 번호(0~8)를 돌려준다.
	int32 GetMealIndex() const { return MealIndex; }

#if !UE_BUILD_SHIPPING
	// 확인용 엔딩 연출 명령(ELB.TestTransform)에서 결과 카드 요약을 맞출 때 쓴다.
	void ApplyJudgeResultForTest(const FELB_JudgeResult& TestResult);
#endif

	// 플레이 HUD가 매 프레임 읽는 지금 끼니 상태.
	FELB_MealHudState GetMealHudState() const;

	// 9끼 판정이 끝난 뒤 결과 카드에 보여 줄 내용.
	FELB_ResultSummary GetResultSummary() const;

	// 계열의 소 이름과 나라(예: "한우 (한국)")를 지금 언어로 돌려준다.
	FText GetCowDisplayText(EELB_CowCategory Category) const;

	// 9끼 판정이 끝나면 불린다. HUD가 결과 카드를 띄운다.
	FSimpleMulticastDelegate OnRunFinished;

	// 음식을 골랐을 때, 음식 하나를 먹기 시작했을 때, 다 먹었을 때, 눕기 배율이 확정됐을 때, 실제로 가구에 누웠을 때, 새 끼니가 시작될 때 불린다. 캐릭터 동작·사운드에 쓴다.
	FSimpleMulticastDelegate OnFoodPicked;
	FSimpleMulticastDelegate OnEatingStarted;
	FSimpleMulticastDelegate OnFoodEaten;
	FSimpleMulticastDelegate OnLieDownConfirmed;
	FSimpleMulticastDelegate OnPlayerLaidDown;
	FSimpleMulticastDelegate OnMealStarted;

	// 캐릭터가 가구 위에 실제로 누웠음을 알린다. 이때부터 다음 끼니까지 빨리감기 시간이 흐른다.
	void NotifyPlayerLaidDown();

	// 판을 시작하지 않고 프로필 계산 결과만 돌려준다(운세 화면용). 날짜가 맞지 않거나 데이터가 없으면 false.
	bool EvaluateProfile(const FELB_PlayerProfile& Profile, FELB_ProfileResult& OutResult) const;

	// 한 판이 시작됐는지.
	bool IsRunStarted() const { return Phase != EMealPhase::NotStarted; }

	// 화면 문구에 쓰는 글꼴 면. 굵기별로 Class Defaults에서 지정한다. 비어 있으면 엔진 기본 글꼴을 쓴다.
	const UFontFace* GetUIRegularFontFace() const { return UIRegularFontFace; }
	const UFontFace* GetUIBoldFontFace() const { return UIBoldFontFace; }

	// 빠른 확인용 임시 프로필(콘솔 명령 ELB.QuickStart가 씀).
	const FELB_PlayerProfile& GetTemporaryProfile() const { return TemporaryProfile; }

	// 끼니 단계별 제한 시간을 확인하고 진행 정보를 화면에 표시한다.
	virtual void Tick(float DeltaSeconds) override;

	// 식탁 단계이고 아직 2개를 다 고르지 않았으면 그 음식을 고른다. 먹는 것은 캐릭터가 식탁에 도착한 뒤다. 골랐으면 true.
	bool TryPickFood(AELB_DiningTable& Table, int32 SlotIndex);

	// 고른 음식 중 다음에 먹을 음식 자리. 없으면 INDEX_NONE.
	int32 GetNextFoodSlotToEat() const;

	// 캐릭터가 음식을 먹기 시작했음을 알린다. 씹는 소리에 쓴다.
	void NotifyEatingStarted() { OnEatingStarted.Broadcast(); }

	// 캐릭터가 그 자리 음식을 다 먹었음을 알린다. 차례가 아니면 무시한다.
	void NotifyFoodEaten(int32 SlotIndex);

	// 음식을 올려 둔 식탁.
	AELB_DiningTable* GetDiningTable() const { return DiningTable; }

	// 음식을 고르거나 먹는 단계인지.
	bool IsAtTablePhase() const { return Phase == EMealPhase::Table; }

	// 판이 시작됐고 아직 9끼가 끝나지 않았는지.
	bool IsRunInProgress() const { return Phase != EMealPhase::NotStarted && Phase != EMealPhase::Finished; }

	// 그 자리에 남아 있는 음식과 행 이름. 비었거나 없는 자리면 nullptr.
	const FELB_FoodRow* GetServedFood(int32 SlotIndex, FName& OutRowName) const;

	// 음식 행 이름으로 음식 데이터를 찾는다. 없으면 nullptr.
	const FELB_FoodRow* FindFood(FName FoodRowName) const;

	// 모든 음식의 행 이름을 첫 번째 계열 순서대로 돌려준다(음식 도감용).
	TArray<FName> GetFoodRowNamesByCategory() const;

	// 이번 판에서 먹은 기록.
	const FELB_MealHistory& GetMealHistory() const { return MealHistory; }

	// 먹는 중이 아니면 배율을 확정하고 눕는다. 안 먹었거나 한 개만 먹었으면 먹은 만큼만 반영한다. 누웠으면 true.
	bool TryLieDown();

	// 지금까지 돋아난 중립 소 부위 수(0~4).
	UFUNCTION(BlueprintPure, Category = "Cow Parts")
	int32 GetCowPartStage() const { return CowPartStage; }

	// 중립 소 부위가 돋아날 때마다 불린다. 플레이어 캐릭터 Blueprint에서 게임 모드를 얻어 이 이벤트에 연결해 부위 메시를 붙인다.
	UPROPERTY(BlueprintAssignable, Category = "Cow Parts")
	FELB_OnCowPartGrown OnCowPartGrown;

protected:
	// 데이터 테이블과 식탁을 확인하고, 화면 흐름이 StartRun을 부를 때까지 기다린다.
	virtual void BeginPlay() override;

	// 확인용 콘솔 명령을 지운다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 한 끼니 안의 진행 단계.
	enum class EMealPhase : uint8
	{
		NotStarted,	// 타이틀·프로필 화면 중이라 아직 끼니가 시작되지 않음
		Table,		// 식탁에 음식이 놓여 있고 2개를 골라 먹는 중
		AfterMeal,	// 2개를 다 먹고 식후 타이머가 흐르는 중
		Lying,		// 누워서 다음 끼니까지 빨리감기 중
		Finished	// 9끼가 모두 끝나고 판정이 나옴
	};

	static constexpr int32 DayCount = 3;
	static constexpr int32 MealsPerDay = 3;
	static constexpr int32 FoodsPerMeal = 2;

	// 데이터 테이블이 지정되어 있고 행 구조가 맞는지 확인한다. 문제가 있으면 로그를 남기고 false.
	bool ValidateDataTables() const;

	// 프로필로 별자리·띠·나이를 계산하고, 점수 보정과 나이 계수를 적용한 시간 값을 정한다.
	void ApplyProfile(const FELB_PlayerProfile& Profile);

	// 해당 번호의 끼니를 시작하고 음식을 뽑는다. 마지막 끼니를 넘으면 판정한다.
	void StartMeal(int32 NewMealIndex);

	// 판마다 다른 출제가 나오게 난수를 준비하고, 이번 판 계열을 추려 그 계열 음식만 모아 둔다.
	void PrepareFoodPicking();

	// 이번 끼니 음식을 ELB_MealPicker로 식탁 자리 수만큼 뽑는다.
	void PickFoodsForMeal();

	// 고른 음식을 먹기까지 기다린 시간과, 마지막으로 먹은 뒤 지난 시간을 센다.
	void TickTable(float DeltaSeconds);

	// 음식 자리를 고른 것으로 처리하고 알린다.
	bool PickFood(int32 SlotIndex);

	// 식탁에 남아 있고 아직 고르지 않은 음식 자리 번호 목록.
	TArray<int32> GetPickableSlots() const;

	// 고른 음식을 모두 먹었으면 식후 단계로 넘어가 식후 타이머를 시작한다.
	void StartAfterMealIfFinished();

	// 확정된 배율로 먹은 음식 점수를 쌓고 누움 단계 또는 다음 끼니로 넘어간다. bImmediate는 "즉시" 구간에 누웠는지다(황금소 조건).
	void FinishMeal(float Multiplier, bool bHeldOut, bool bImmediate);

	// 9끼 점수로 판정하고 결과를 로그에 남긴다.
	void JudgeFinalResult();

	// 지금 소력으로 소 부위 단계를 다시 계산하고, 새로 돋아난 부위마다 이벤트를 부른다.
	void UpdateCowPartStage();

	// 음식 행 이름으로 화면·로그용 음식 이름을 돌려준다.
	FString GetFoodDisplayName(FName FoodRowName) const;

	// 로그용 끼니 이름(예: "1일차 아침")을 돌려준다.
	FString GetMealLabel() const;

	// 음식 데이터 테이블. 행 구조는 ELB_FoodRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> FoodTable;

	// 소 데이터 테이블. 행 구조는 ELB_CowRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> CowTable;

	// 결과 소 외형을 보여 줄 표시용 소 Blueprint 클래스.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TSubclassOf<AELB_DisplayCow> DisplayCowClass;

	// 9끼 종료 후 3일차 밤 변신 연출을 맡는 컴포넌트.
	UPROPERTY(VisibleAnywhere, Category = "Transform")
	TObjectPtr<UELB_TransformComponent> TransformComponent;

	// 끼니별 아침·점심·저녁 및 3일차 밤 조명을 맡는 컴포넌트.
	UPROPERTY(VisibleAnywhere, Category = "Lighting")
	TObjectPtr<UELB_RoomLightingComponent> RoomLightingComponent;

	// 배경음악과 효과음 재생을 맡는 컴포넌트.
	UPROPERTY(VisibleAnywhere, Category = "Sound")
	TObjectPtr<UELB_AudioComponent> AudioComponent;

	// 먹기·눕기·변신·버튼 효과음과 배경음악 에셋을 담는 사운드 데이터 에셋.
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<UELB_SoundConfigDataAsset> SoundConfig;

	// 별자리 데이터 테이블. 행 구조는 ELB_ZodiacRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> ZodiacTable;

	// 설날 양력 날짜표. 행 구조는 ELB_LunarNewYearRow.
	UPROPERTY(EditDefaultsOnly, Category = "Data")
	TObjectPtr<UDataTable> LunarNewYearTable;

	// 콘솔 명령 ELB.QuickStart로 화면을 건너뛰고 바로 시작할 때 쓰는 임시 프로필.
	UPROPERTY(EditDefaultsOnly, Category = "Profile")
	FELB_PlayerProfile TemporaryProfile;

	// 화면 문구의 보통 굵기 글꼴 면.
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TObjectPtr<UFontFace> UIRegularFontFace;

	// 화면 문구의 굵은 글꼴 면.
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TObjectPtr<UFontFace> UIBoldFontFace;

	// 만 나이 구간별 나이 계수. 낮은 나이 구간부터 순서대로 둔다.
	UPROPERTY(EditDefaultsOnly, Category = "Profile")
	TArray<FELB_AgeTier> AgeTiers;

	// 모든 나이 구간을 넘은 나이의 나이 계수.
	UPROPERTY(EditDefaultsOnly, Category = "Profile", meta = (ClampMin = "0.1"))
	float OverAgeTimeScale = 1.4f;

	// 행운 계열 태그 몫에 곱하는 값.
	UPROPERTY(EditDefaultsOnly, Category = "Profile", meta = (ClampMin = "0.0"))
	float LuckyCategoryMultiplier = 1.5f;

	// 소띠일 때 모든 점수에 곱하는 값.
	UPROPERTY(EditDefaultsOnly, Category = "Profile", meta = (ClampMin = "0.0"))
	float OxYearMultiplier = 1.1f;

	// 고른 음식을 먹기까지(식탁 도착 포함) 기다리는 최대 시간(초). 넘으면 길이 막힌 것으로 보고 도착하지 않아도 먹는다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "1.0"))
	float MaxWaitForEating = 5.0f;

	// 2개를 먹은 뒤 눕지 않고 버틸 수 있는 최대 시간(초). 넘기면 버팀으로 처리한다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.1"))
	float AfterMealTimeLimit = 10.0f;

	// 누운 뒤 다음 끼니가 시작될 때까지의 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float LyingFastForwardTime = 3.0f;

	// 눕기가 확정된 뒤 캐릭터가 가구까지 걸어가 눕기를 기다리는 최대 시간(초). 넘으면 눕지 않아도 빨리감기를 시작한다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float MaxWaitForLyingDown = 5.0f;

	// 한 판에 나오는 계열 수. 행운 계열은 반드시 들어간다. 0이면 모든 계열이 나온다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0"))
	int32 RunCategoryCount = 8;

	// 식후 경과 시간 구간별 눕기 배율. 짧은 구간부터 순서대로 둔다.
	UPROPERTY(EditDefaultsOnly, Category = "Meal")
	TArray<FELB_LieDownTier> LieDownTiers;

	// 끝까지 눕지 않은 끼니(버팀)에 적용하는 배율.
	UPROPERTY(EditDefaultsOnly, Category = "Meal", meta = (ClampMin = "0.0"))
	float HoldOutMultiplier = 0.0f;

	// 이 소력 이상이면 반인반소.
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0"))
	float HalfCowMinPower = 140.0f;

	// 이 소력 이상이면 완전한 소.
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0"))
	float CowMinPower = 200.0f;

	// 귀, 꼬리, 뿔, 코가 차례로 돋아나는 소력 기준. 앞에서부터 EELB_CowPart 순서와 짝을 이룬다.
	UPROPERTY(EditDefaultsOnly, Category = "Cow Parts")
	TArray<float> CowPartThresholds;

	// 가구에 실제로 누운 뒤 소 부위가 돋아나기까지 기다리는 시간(초). 눕는 자세가 먼저 보인 뒤 변화가 나타나게 한다.
	UPROPERTY(EditDefaultsOnly, Category = "Cow Parts", meta = (ClampMin = "0.0"))
	float CowPartGrowDelayAfterLying = 0.3f;

	// (1위 − 2위)가 1위 점수의 이 비율보다 작으면 잡종소.
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HybridGapRatio = 0.10f;

	// 황금소가 되는 데 필요한 최소 순도(%).
	UPROPERTY(EditDefaultsOnly, Category = "Judge", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float GoldenMinPurity = 35.0f;

	// 음식을 올려 둘 맵의 식탁.
	UPROPERTY(Transient)
	TObjectPtr<AELB_DiningTable> DiningTable;

	EMealPhase Phase = EMealPhase::NotStarted;

	// 데이터 테이블과 식탁이 준비되어 판을 시작할 수 있는지. BeginPlay에서 정한다.
	bool bReadyToRun = false;

	// 확인용 자동 진행(콘솔 명령 ELB.AutoPlay). 개발 빌드에서만 쓴다.
	// 식탁에서는 AutoPlayCategory 태그 음식을 먼저 먹고(없으면 아무거나), 식후에는 바로 눕는다. 계열이 비어 있으면 아무 음식이나 먹는다.
	void HandleAutoPlayCommand(const TArray<FString>& Args);
	void TickAutoPlay();
	bool bAutoPlay = false;
	TOptional<EELB_CowCategory> AutoPlayCategory;
	IConsoleObject* AutoPlayCommand = nullptr;

	// 0부터 시작하는 끼니 번호. 0~2는 1일차, 3~5는 2일차, 6~8은 3일차.
	int32 MealIndex = 0;

	// 현재 단계가 시작된 뒤 흐른 시간(초).
	float PhaseElapsedSeconds = 0.0f;

	// 누움 단계에서 캐릭터가 실제로 누웠는지, 이번 누움에서 소 부위 단계 갱신을 마쳤는지, 눕기를 기다린 시간(초).
	bool bPlayerLaidDown = false;
	bool bCowPartUpdatedThisLying = false;
	float LyingWaitSeconds = 0.0f;

	// 이번 끼니에 고른 음식과 먹은 상태, 마지막으로 고르거나 먹은 뒤 기다린 시간(초).
	FELB_MealOrder MealOrder;
	float EatWaitSeconds = 0.0f;

	// 이번 끼니에 마지막으로 음식을 다 먹은 뒤 지난 시간(초). 한 개만 먹고 누울 때 배율을 정한다.
	float SecondsSinceEaten = 0.0f;

	// 이번 판에서 끼니마다 먹은 음식.
	FELB_MealHistory MealHistory;

	// 이번 끼니에 식탁 자리마다 놓인 음식의 행 이름. 인덱스가 음식 자리 번호다.
	TArray<FName> ServedFoodRowNames;

	// 이번 끼니에 먹은 음식의 행 이름.
	TArray<FName> EatenFoodRowNames;

	// 이번 판에 나올 수 있는 음식의 행 이름과 태그. 같은 인덱스가 같은 음식이다.
	TArray<FName> RunFoodRowNames;
	TArray<TArray<EELB_CowCategory>> RunFoodTags;

	// 출제에 쓰는 난수. 판 시작에 새 씨앗으로 초기화한다.
	FRandomStream FoodRandom;

	// 이번 판의 프로필(성별을 결과 코멘트에 씀). 저장하지 않는다.
	FELB_PlayerProfile ActiveProfile;

	// 판정 결과로 바뀐 도감 기록. Finished 단계에서만 의미가 있다.
	EELB_DexRecordChange RecordChange = EELB_DexRecordChange::None;

	// "즉시" 구간에 누운 끼니 수. 9끼 모두면 황금소 조건 하나를 채운다.
	int32 ImmediateMealCount = 0;

	// 지금까지 돋아난 중립 소 부위 수.
	int32 CowPartStage = 0;

	// 판 시작에 계산한 프로필 결과.
	FELB_ProfileResult ProfileResult;

	// 프로필로 정한 점수 보정.
	FELB_ScoreBonus ScoreBonus;

	// 나이 계수를 곱한 눕기 배율 구간과 식후 최대 시간. 판 동안 이 값을 쓴다.
	TArray<FELB_LieDownTier> EffectiveLieDownTiers;
	float EffectiveAfterMealTimeLimit = 10.0f;

	// 지금까지 쌓인 계열 점수. 플레이 중 화면에는 보이지 않는다.
	FELB_CategoryScores CategoryScores;

	// 9끼가 끝난 뒤의 판정 결과. Finished 단계에서만 의미가 있다.
	FELB_JudgeResult FinalResult;
};
