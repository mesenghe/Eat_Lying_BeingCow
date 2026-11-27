// 도감 기록 규칙(ELB_CowDex)을 검증한다. 에디터의 Session Frontend → Automation에서 `EatLyingBeingCow`로 찾아 실행한다.

#include "../ELB_SaveGame.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FELB_SaveRecordTest, "EatLyingBeingCow.SaveRecord.CowDex",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// 결과 종류별 키, 처음 발견, 순도가 오를 때만 갱신, 저장 데이터에 개인 정보 칸이 없음을 확인한다.
bool FELB_SaveRecordTest::RunTest(const FString& Parameters)
{
	FELB_JudgeResult Result;
	Result.Outcome = EELB_JudgeOutcome::Cow;
	Result.TopCategory = EELB_CowCategory::Korea;
	TestEqual(TEXT("소 키"), ELB_CowDex::GetResultKey(Result), FName(TEXT("Cow_Korea")));
	Result.Outcome = EELB_JudgeOutcome::Human;
	TestEqual(TEXT("사람 키"), ELB_CowDex::GetResultKey(Result), FName(TEXT("Human")));
	Result.Outcome = EELB_JudgeOutcome::HalfCow;
	TestEqual(TEXT("반인반소 키"), ELB_CowDex::GetResultKey(Result), FName(TEXT("HalfCow")));
	Result.Outcome = EELB_JudgeOutcome::Hybrid;
	TestEqual(TEXT("잡종소 키"), ELB_CowDex::GetResultKey(Result), FName(TEXT("Hybrid")));
	Result.Outcome = EELB_JudgeOutcome::Golden;
	TestEqual(TEXT("황금소 키"), ELB_CowDex::GetResultKey(Result), FName(TEXT("Golden")));

	TMap<FName, float> Records;
	TestTrue(TEXT("처음 발견은 기록"), ELB_CowDex::RecordResult(Records, TEXT("Cow_Korea"), 60.0f));
	TestFalse(TEXT("낮은 순도는 무시"), ELB_CowDex::RecordResult(Records, TEXT("Cow_Korea"), 40.0f));
	TestFalse(TEXT("같은 순도는 무시"), ELB_CowDex::RecordResult(Records, TEXT("Cow_Korea"), 60.0f));
	TestEqual(TEXT("최고 순도 유지"), Records.FindRef(TEXT("Cow_Korea")), 60.0f);
	TestTrue(TEXT("높은 순도는 갱신"), ELB_CowDex::RecordResult(Records, TEXT("Cow_Korea"), 75.0f));
	TestEqual(TEXT("최고 순도 갱신"), Records.FindRef(TEXT("Cow_Korea")), 75.0f);
	TestTrue(TEXT("다른 결과는 따로 기록"), ELB_CowDex::RecordResult(Records, TEXT("Human"), 20.0f));
	TestEqual(TEXT("발견 2개"), Records.Num(), 2);

	// 저장 데이터에는 도감 기록과 언어만 있어야 한다(GDD 7번: 생년월일·성별 저장 안 함).
	TArray<FString> PropertyNames;
	for (TFieldIterator<FProperty> It(UELB_SaveGame::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		PropertyNames.Add(It->GetName());
	}
	PropertyNames.Sort();
	TestEqual(TEXT("저장 칸은 BestPurityByResult, Language뿐"), FString::Join(PropertyNames, TEXT(",")), FString(TEXT("BestPurityByResult,Language")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
