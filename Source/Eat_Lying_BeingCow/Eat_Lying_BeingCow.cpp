// Copyright Epic Games, Inc. All Rights Reserved.

#include "Eat_Lying_BeingCow.h"

#include "Internationalization/StringTableRegistry.h"
#include "Modules/ModuleManager.h"

// 게임 모듈. 시작할 때 화면 문구의 원문 테이블(Content/StringTables의 CSV)을 등록한다.
class FEat_Lying_BeingCowModule : public FDefaultGameModuleImpl
{
public:
	// 데이터 테이블과 C++이 LOCTABLE("ST_…", 키)로 문구를 찾기 전에 등록해야 한다. 번역 수집기도 이 줄을 읽어 CSV를 찾는다.
	virtual void StartupModule() override
	{
		LOCTABLE_FROMFILE_GAME("ST_Foods", "ST_Foods", "StringTables/ST_Foods.csv");
		LOCTABLE_FROMFILE_GAME("ST_Cows", "ST_Cows", "StringTables/ST_Cows.csv");
		LOCTABLE_FROMFILE_GAME("ST_Zodiacs", "ST_Zodiacs", "StringTables/ST_Zodiacs.csv");
		LOCTABLE_FROMFILE_GAME("ST_UI", "ST_UI", "StringTables/ST_UI.csv");
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE( FEat_Lying_BeingCowModule, Eat_Lying_BeingCow, "Eat_Lying_BeingCow" );
