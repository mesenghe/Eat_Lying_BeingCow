// 끼니마다 식탁에 올릴 음식을 고르는 출제 규칙(겹치지 않는 무작위, 목표 계열 보장)을 계산한다. 월드나 액터에 의존하지 않아 정해진 난수 씨앗으로 자동 테스트할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"

namespace ELB_MealPicker
{
	// 전체 끼니 중 목표 계열 음식을 보장할 끼니를 무작위로 정한다. 결과의 인덱스가 끼니 번호이고 true면 보장 끼니다.
	EAT_LYING_BEINGCOW_API TArray<bool> PickGuaranteedMeals(int32 MealCount, int32 GuaranteedMealCount, FRandomStream& Random);

	// 음식 목록(음식마다 태그 목록)에서 겹치지 않게 PickCount개를 골라 음식 인덱스로 돌려준다.
	// GuaranteedCategory가 있으면 그 계열 태그를 가진 음식을 최소 1개 넣는다. 그런 음식이 없으면 보장 없이 고른다.
	// 보장 음식이 늘 같은 자리에 오지 않도록 결과 순서를 섞는다.
	EAT_LYING_BEINGCOW_API TArray<int32> PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount,
		TOptional<EELB_CowCategory> GuaranteedCategory, FRandomStream& Random);
}
