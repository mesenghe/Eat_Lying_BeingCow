// 한 끼니에 고른 음식 자리의 순서와 어디까지 먹었는지를 관리한다. 화면이나 시간은 다루지 않는다.

#pragma once

#include "CoreMinimal.h"

struct EAT_LYING_BEINGCOW_API FELB_MealOrder
{
	// 새 끼니를 시작한다. FoodLimit는 이번 끼니에 먹어야 하는 개수다.
	void Reset(int32 FoodLimit);

	// 음식 자리를 고른다. 이미 다 골랐거나 같은 자리를 다시 고르면 false.
	bool TryPick(int32 SlotIndex);

	// 더 고를 음식이 없을 때, 지금까지 고른 개수만 먹기로 한다.
	void StopPicking();

	// 다음에 먹을 음식 자리. 고른 음식을 다 먹었으면 INDEX_NONE.
	int32 GetNextSlot() const;

	// 다음 차례 음식을 먹은 것으로 처리한다. 차례가 아닌 자리면 false.
	bool MarkEaten(int32 SlotIndex);

	bool IsPicked(int32 SlotIndex) const { return PickedSlots.Contains(SlotIndex); }
	int32 GetPickedCount() const { return PickedSlots.Num(); }
	int32 GetEatenCount() const { return EatenCount; }

	// 먹어야 하는 개수를 모두 골랐는지, 고른 음식 중 아직 안 먹은 것이 있는지, 모두 골라 다 먹었는지.
	bool IsFullyPicked() const { return PickedSlots.Num() >= Limit; }
	bool HasPending() const { return EatenCount < PickedSlots.Num(); }
	bool IsFinished() const { return IsFullyPicked() && !HasPending(); }

private:
	TArray<int32> PickedSlots;
	int32 EatenCount = 0;
	int32 Limit = 0;
};
