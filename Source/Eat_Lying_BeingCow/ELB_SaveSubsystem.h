// 게임이 켜져 있는 동안 저장 데이터(도감 기록, 언어 설정)를 들고 있고, 바뀔 때마다 디스크에 저장한다. 저장된 언어를 화면 문구에 적용한다. 게임 인스턴스와 함께 자동으로 만들어진다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ELB_SaveSubsystem.generated.h"

class IConsoleObject;
class UELB_SaveGame;
enum class EELB_DexRecordChange : uint8;
struct FELB_JudgeResult;

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_SaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 저장 파일을 불러온다. 없으면 새로 만들고 언어는 시스템 언어(한국어가 아니면 English)로 시작한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 임시 콘솔 명령을 지우고, 에디터에서는 게임 언어 미리 보기를 끈다.
	virtual void Deinitialize() override;

	// 저장하지 않고, 이 결과를 기록하면 도감이 어떻게 바뀌는지만 돌려준다.
	EELB_DexRecordChange PreviewRecordChange(const FELB_JudgeResult& Result) const;

	// 판정 결과를 도감에 기록하고 저장한다. 기록이 어떻게 바뀌었는지 돌려준다.
	EELB_DexRecordChange RecordJudgeResult(const FELB_JudgeResult& Result);

	// 이 키(ELB_CowDex 키)의 결과를 발견했는지.
	UFUNCTION(BlueprintPure, Category = "Save")
	bool IsDiscovered(FName ResultKey) const;

	// 이 키의 최고 순도(%). 발견하지 않았으면 0.
	UFUNCTION(BlueprintPure, Category = "Save")
	float GetBestPurity(FName ResultKey) const;

	// 발견한 결과 수.
	UFUNCTION(BlueprintPure, Category = "Save")
	int32 GetDiscoveredCount() const;

	UFUNCTION(BlueprintPure, Category = "Save")
	EELB_Language GetLanguage() const;

	// 언어 설정값을 바꾸고 저장한 뒤 화면 문구에 바로 적용한다.
	UFUNCTION(BlueprintCallable, Category = "Save")
	void SetLanguage(EELB_Language NewLanguage);

	// 로그용으로 발견한 결과를 "Cow_Korea 75%, Human 20%"처럼 만든다.
	FString DescribeRecords() const;

private:
	// 지금 데이터를 저장 슬롯에 쓴다. 실패하면 경고를 남긴다.
	void Save() const;

	// 저장된 언어를 게임 문구에 적용한다. 에디터(PIE)에서는 에디터 화면 언어는 두고 게임 문구만 미리 보기로 바꾼다.
	void ApplyLanguage() const;

	// 설정 화면 전까지 쓰는 임시 콘솔 명령 `ELB.Language Korean|English`.
	void HandleLanguageCommand(const TArray<FString>& Args);

	IConsoleObject* LanguageCommand = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UELB_SaveGame> SaveGame;
};
