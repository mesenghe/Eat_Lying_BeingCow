#include "ELB_SaveGame.h"

FName ELB_CowDex::GetResultKey(const FELB_JudgeResult& Result)
{
	switch (Result.Outcome)
	{
	case EELB_JudgeOutcome::Human:
		return TEXT("Human");
	case EELB_JudgeOutcome::HalfCow:
		return TEXT("HalfCow");
	case EELB_JudgeOutcome::Hybrid:
		return TEXT("Hybrid");
	case EELB_JudgeOutcome::Golden:
		return TEXT("Golden");
	case EELB_JudgeOutcome::Cow:
		break;
	}
	return GetCowKey(Result.TopCategory);
}

// enum에 적은 계열 이름을 키에 넣어, 계열 순서가 바뀌어도 저장 기록이 다른 소로 옮겨 가지 않게 한다.
FName ELB_CowDex::GetCowKey(EELB_CowCategory Category)
{
	return FName(*(TEXT("Cow_") + StaticEnum<EELB_CowCategory>()->GetNameStringByValue(static_cast<int64>(Category))));
}

bool ELB_CowDex::RecordResult(TMap<FName, float>& InOutBestPurity, FName ResultKey, float PurityPercent)
{
	float* Best = InOutBestPurity.Find(ResultKey);
	if (Best == nullptr)
	{
		InOutBestPurity.Add(ResultKey, PurityPercent);
		return true;
	}
	if (PurityPercent > *Best)
	{
		*Best = PurityPercent;
		return true;
	}
	return false;
}
