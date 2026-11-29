#include "ELB_MealOrder.h"

void FELB_MealOrder::Reset(int32 FoodLimit)
{
	PickedSlots.Reset();
	EatenCount = 0;
	Limit = FoodLimit;
}

bool FELB_MealOrder::TryPick(int32 SlotIndex)
{
	if (IsFullyPicked() || IsPicked(SlotIndex))
	{
		return false;
	}
	PickedSlots.Add(SlotIndex);
	return true;
}

void FELB_MealOrder::StopPicking()
{
	Limit = PickedSlots.Num();
}

// 고른 순서대로 먹으므로 먹은 개수가 곧 다음 차례다.
int32 FELB_MealOrder::GetNextSlot() const
{
	return HasPending() ? PickedSlots[EatenCount] : INDEX_NONE;
}

bool FELB_MealOrder::MarkEaten(int32 SlotIndex)
{
	if (SlotIndex == INDEX_NONE || SlotIndex != GetNextSlot())
	{
		return false;
	}
	++EatenCount;
	return true;
}
