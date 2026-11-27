#include "ELB_DiningTable.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"

// 음식 자리 4개를 식탁 기준 컴포넌트 아래에 만든다.
AELB_DiningTable::AELB_DiningTable()
{
	FoodSlot1 = CreateFoodSlot(TEXT("FoodSlot1"));
	FoodSlot2 = CreateFoodSlot(TEXT("FoodSlot2"));
	FoodSlot3 = CreateFoodSlot(TEXT("FoodSlot3"));
	FoodSlot4 = CreateFoodSlot(TEXT("FoodSlot4"));
}

// 음식은 커서 클릭에는 맞아야 하지만, 식탁 위에 있으므로 길찾기 영역에는 영향을 주지 않게 한다.
UStaticMeshComponent* AELB_DiningTable::CreateFoodSlot(FName SlotName)
{
	UStaticMeshComponent* FoodSlot = CreateDefaultSubobject<UStaticMeshComponent>(SlotName);
	FoodSlot->SetupAttachment(GetRootComponent());
	// 끼니마다 보이기·숨기기가 바뀌므로 움직일 수 있는 컴포넌트로 둔다.
	FoodSlot->SetMobility(EComponentMobility::Movable);
	FoodSlot->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	FoodSlot->SetCanEverAffectNavigation(false);
	return FoodSlot;
}

// 음식 자리 4개를 번호 순서대로 모은다.
TArray<UStaticMeshComponent*, TInlineAllocator<4>> AELB_DiningTable::GetFoodSlots() const
{
	return { FoodSlot1, FoodSlot2, FoodSlot3, FoodSlot4 };
}

// 끼니가 시작될 때 음식 4개를 모두 다시 올린다.
void AELB_DiningTable::ServeAllFoods()
{
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		SetFoodServed(SlotIndex, true);
	}
}

// 모든 끼니가 끝나면 식탁을 비운다.
void AELB_DiningTable::ClearAllFoods()
{
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		SetFoodServed(SlotIndex, false);
	}
}

// 클릭으로 맞은 컴포넌트를 음식 자리와 비교해 번호를 찾는다.
int32 AELB_DiningTable::FindFoodSlotIndex(const UPrimitiveComponent* Component) const
{
	if (Component == nullptr)
	{
		return INDEX_NONE;
	}

	return GetFoodSlots().IndexOfByKey(Component);
}

// 숨겨진 음식 자리는 이미 먹은 것으로 본다.
bool AELB_DiningTable::IsFoodServed(int32 SlotIndex) const
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> FoodSlots = GetFoodSlots();
	return FoodSlots.IsValidIndex(SlotIndex) && FoodSlots[SlotIndex]->IsVisible();
}

// 먹은 음식을 식탁에서 치운다.
void AELB_DiningTable::RemoveFood(int32 SlotIndex)
{
	SetFoodServed(SlotIndex, false);
}

// 남은 음식 자리 번호를 모은다. 제한 시간이 끝났을 때 무작위로 먹일 후보로 쓴다.
TArray<int32> AELB_DiningTable::GetServedFoodSlotIndices() const
{
	TArray<int32> ServedIndices;
	for (int32 SlotIndex = 0; SlotIndex < GetFoodSlots().Num(); ++SlotIndex)
	{
		if (IsFoodServed(SlotIndex))
		{
			ServedIndices.Add(SlotIndex);
		}
	}
	return ServedIndices;
}

// 게임 모드가 끼니마다 뽑을 음식 수를 이 값에 맞춘다.
int32 AELB_DiningTable::GetFoodSlotCount() const
{
	return GetFoodSlots().Num();
}

// 메시가 비어 있으면 컴포넌트 이름(FoodSlot1 등)으로 대신한다.
FString AELB_DiningTable::GetFoodSlotShapeName(int32 SlotIndex) const
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> FoodSlots = GetFoodSlots();
	if (!FoodSlots.IsValidIndex(SlotIndex))
	{
		return FString();
	}

	const UStaticMesh* SlotMesh = FoodSlots[SlotIndex]->GetStaticMesh();
	return SlotMesh != nullptr ? SlotMesh->GetName() : FoodSlots[SlotIndex]->GetName();
}

// 보이지 않는 음식이 클릭되지 않도록 보이기와 충돌을 함께 바꾼다.
void AELB_DiningTable::SetFoodServed(int32 SlotIndex, bool bServed)
{
	const TArray<UStaticMeshComponent*, TInlineAllocator<4>> FoodSlots = GetFoodSlots();
	if (!FoodSlots.IsValidIndex(SlotIndex))
	{
		return;
	}

	FoodSlots[SlotIndex]->SetVisibility(bServed);
	FoodSlots[SlotIndex]->SetCollisionEnabled(bServed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}
