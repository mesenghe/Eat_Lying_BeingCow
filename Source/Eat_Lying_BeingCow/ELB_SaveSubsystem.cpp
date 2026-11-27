#include "ELB_SaveSubsystem.h"

#include "ELB_SaveGame.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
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
}

bool UELB_SaveSubsystem::RecordJudgeResult(const FELB_JudgeResult& Result)
{
	const bool bChanged = ELB_CowDex::RecordResult(SaveGame->BestPurityByResult, ELB_CowDex::GetResultKey(Result), Result.PurityPercent);
	if (bChanged)
	{
		Save();
	}
	return bChanged;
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
