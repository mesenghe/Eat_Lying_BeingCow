// 끼니마다 식탁에 올릴 음식을 고르는 출제 규칙(판에 나올 계열 추리기, 서로 다른 계열을 고르게 뽑기)을 계산한다. 월드나 액터에 의존하지 않아 정해진 난수 씨앗으로 자동 테스트할 수 있다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"

namespace ELB_MealPicker
{
	// 이번 판에 나올 계열을 CategoryCount개 고른다. Required(행운 계열)가 있으면 반드시 넣는다. 0 이하이거나 전체보다 많으면 모든 계열이다.
	EAT_LYING_BEINGCOW_API TSet<EELB_CowCategory> PickRunCategories(int32 CategoryCount, TOptional<EELB_CowCategory> Required, FRandomStream& Random);

	// 음식의 태그가 모두 이번 판 계열 안에 있는지.
	EAT_LYING_BEINGCOW_API bool IsFoodInRun(const TArray<EELB_CowCategory>& Tags, const TSet<EELB_CowCategory>& RunCategories);

	// 음식 목록(음식마다 태그 목록)에서 겹치지 않게 PickCount개를 골라 음식 인덱스로 돌려준다.
	// 음식 수가 많은 계열이 더 자주 나오지 않게 계열을 먼저 뽑고 그 계열 음식을 하나 고른다. 이미 나온 계열이 섞인 음식은 빼고,
	// 자리가 남으면 남은 음식으로 채운다. 결과 순서는 섞는다.
	EAT_LYING_BEINGCOW_API TArray<int32> PickFoods(const TArray<TArray<EELB_CowCategory>>& FoodTags, int32 PickCount, FRandomStream& Random);
}
