// 디스크에 남기는 저장 데이터(발견한 결과와 결과별 최고 순도, 언어 설정)와 도감 기록 갱신 규칙을 정의한다. 생년월일과 성별은 저장하지 않는다(GDD 7번).

#pragma once

#include "CoreMinimal.h"
#include "ELB_CowJudge.h"
#include "ELB_GameTypes.h"
#include "GameFramework/SaveGame.h"
#include "ELB_SaveGame.generated.h"

// 저장 파일 한 개의 내용. 필드를 추가할 때는 개인 정보가 들어가지 않는지 확인한다.
UCLASS()
class EAT_LYING_BEINGCOW_API UELB_SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	// 발견한 결과의 키(예: Cow_Korea, Human, Hybrid)와 그 결과의 최고 순도(%).
	UPROPERTY()
	TMap<FName, float> BestPurityByResult;

	// 마지막으로 고른 화면 언어.
	UPROPERTY()
	EELB_Language Language = EELB_Language::Korean;
};

namespace ELB_CowDex
{
	// 판정 결과의 도감 키. 소는 계열마다(Cow_Korea), 특수 결과는 종류마다(Human, HalfCow, Hybrid, Golden) 하나다.
	EAT_LYING_BEINGCOW_API FName GetResultKey(const FELB_JudgeResult& Result);

	// 소 한 종의 도감 키(Cow_Korea 등).
	EAT_LYING_BEINGCOW_API FName GetCowKey(EELB_CowCategory Category);

	// 결과를 기록한다. 처음 발견했거나 최고 순도가 올랐으면 true. 순도가 같거나 낮으면 기록을 바꾸지 않는다.
	EAT_LYING_BEINGCOW_API bool RecordResult(TMap<FName, float>& InOutBestPurity, FName ResultKey, float PurityPercent);
}
