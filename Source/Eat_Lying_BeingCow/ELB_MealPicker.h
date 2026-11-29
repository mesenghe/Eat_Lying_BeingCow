// 끼니마다 식탁에 올릴 음식을 고르는 출제 규칙(겹치지 않는 무작위, 되도록 서로 다른 계열)을 계산한다. 월드나 액터에 의존하지 않아 정해진 난수 씨앗으로 자동 테스트할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"

namespace ELB_MealPicker
{
	// 음식 목록(음식마다 태그 목록)에서 겹치지 않게 PickCount개를 골라 음식 인덱스로 돌려준다.
	// 이미 고른 음식과 계열 태그가 겹치지 않는 음식을 먼저 고르고, 자리가 남으면 남은 음식으로 채운다. 결과 순서는 섞는다.
	EAT_LYING_BEINGCOW_API TArray<int32> PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount, FRandomStream& Random);
}
