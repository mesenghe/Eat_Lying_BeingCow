#include "ELB_SaveSubsystem.h"

#include "ELB_RunSummary.h"
#include "ELB_SaveGame.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/TextLocalizationManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// 저장 슬롯 이름과 사용자 번호. 싱글 게임이라 하나만 쓴다.
	const TCHAR* const SaveSlotName = TEXT("ELB_Save");
	constexpr int32 SaveUserIndex = 0;
}

void UELB_SaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex))
	{
		SaveGame = Cast<UELB_SaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveUserIndex));
	}

	if (SaveGame == nullptr)
	{
		SaveGame = Cast<UELB_SaveGame>(UGameplayStatics::CreateSaveGameObject(UELB_SaveGame::StaticClass()));
		const FString SystemLanguage = FInternationalization::Get().GetCurrentCulture()->GetTwoLetterISOLanguageName();
		SaveGame->Language = SystemLanguage == TEXT("ko") ? EELB_Language::Korean : EELB_Language::English;
		UE_LOG(LogTemp, Log, TEXT("ELB_SaveSubsystem: 저장 파일이 없어 새로 만듭니다. 시작 언어: %s"),
			*StaticEnum<EELB_Language>()->GetNameStringByValue(static_cast<int64>(SaveGame->Language)));
	}

	ApplyLanguage();

#if !UE_BUILD_SHIPPING
	LanguageCommand = IConsoleManager::Get().RegisterConsoleCommand(TEXT("ELB.Language"),
		TEXT("확인용: 화면 언어를 바꾸고 저장한다. 예: ELB.Language Korean / ELB.Language English"),
		FConsoleCommandWithArgsDelegate::CreateUObject(this, &UELB_SaveSubsystem::HandleLanguageCommand));
#endif
}

void UELB_SaveSubsystem::Deinitialize()
{
	if (LanguageCommand != nullptr)
	{
		IConsoleManager::Get().UnregisterConsoleObject(LanguageCommand);
		LanguageCommand = nullptr;
	}

#if WITH_EDITOR
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().DisableGameLocalizationPreview();
	}
#endif

	Super::Deinitialize();
}

// PIE에서 SetCurrentCulture를 쓰면 에디터 화면까지 한국어로 바뀌므로, 에디터에서는 게임 문구 미리 보기만 켠다.
void UELB_SaveSubsystem::ApplyLanguage() const
{
	const FString CultureName = SaveGame->Language == EELB_Language::Korean ? TEXT("ko") : TEXT("en");
#if WITH_EDITOR
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().EnableGameLocalizationPreview(CultureName);
	}
	else
#endif
	{
		FInternationalization::Get().SetCurrentCulture(CultureName);
	}

	UE_LOG(LogTemp, Log, TEXT("ELB_SaveSubsystem: 화면 언어 %s(%s) 적용. 예: %s, %s"),
		*StaticEnum<EELB_Language>()->GetNameStringByValue(static_cast<int64>(SaveGame->Language)), *CultureName,
		*FText::FromStringTable(TEXT("ST_Foods"), TEXT("Jjajangmyeon")).ToString(),
		*FText::FromStringTable(TEXT("ST_UI"), TEXT("Result_HalfCow")).ToString());
}

void UELB_SaveSubsystem::HandleLanguageCommand(const TArray<FString>& Args)
{
	const int64 Value = Args.IsEmpty() ? INDEX_NONE : StaticEnum<EELB_Language>()->GetValueByNameString(Args[0]);
	if (Value == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("ELB_SaveSubsystem: 사용법: ELB.Language Korean 또는 ELB.Language English"));
		return;
	}
	SetLanguage(static_cast<EELB_Language>(Value));
}

EELB_DexRecordChange UELB_SaveSubsystem::PreviewRecordChange(const FELB_JudgeResult& Result) const
{
	const FName ResultKey = ELB_CowDex::GetResultKey(Result);
	if (!IsDiscovered(ResultKey))
	{
		return EELB_DexRecordChange::NewFound;
	}
	return Result.PurityPercent > GetBestPurity(ResultKey) ? EELB_DexRecordChange::NewBest : EELB_DexRecordChange::None;
}

EELB_DexRecordChange UELB_SaveSubsystem::RecordJudgeResult(const FELB_JudgeResult& Result)
{
	const EELB_DexRecordChange Change = PreviewRecordChange(Result);
	if (ELB_CowDex::RecordResult(SaveGame->BestPurityByResult, ELB_CowDex::GetResultKey(Result), Result.PurityPercent))
	{
		Save();
	}
	return Change;
}

bool UELB_SaveSubsystem::IsDiscovered(FName ResultKey) const
{
	return SaveGame->BestPurityByResult.Contains(ResultKey);
}

float UELB_SaveSubsystem::GetBestPurity(FName ResultKey) const
{
	return SaveGame->BestPurityByResult.FindRef(ResultKey);
}

int32 UELB_SaveSubsystem::GetDiscoveredCount() const
{
	return SaveGame->BestPurityByResult.Num();
}

EELB_Language UELB_SaveSubsystem::GetLanguage() const
{
	return SaveGame->Language;
}

void UELB_SaveSubsystem::SetLanguage(EELB_Language NewLanguage)
{
	if (SaveGame->Language != NewLanguage)
	{
		SaveGame->Language = NewLanguage;
		Save();
	}
	ApplyLanguage();
}

FString UELB_SaveSubsystem::DescribeRecords() const
{
	TArray<FString> Parts;
	for (const TPair<FName, float>& Record : SaveGame->BestPurityByResult)
	{
		Parts.Add(FString::Printf(TEXT("%s %.0f%%"), *Record.Key.ToString(), Record.Value));
	}
	return Parts.IsEmpty() ? TEXT("없음") : FString::Join(Parts, TEXT(", "));
}

void UELB_SaveSubsystem::Save() const
{
	if (!UGameplayStatics::SaveGameToSlot(SaveGame, SaveSlotName, SaveUserIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("ELB_SaveSubsystem: 저장 슬롯 %s에 저장하지 못했습니다."), SaveSlotName);
	}
}
