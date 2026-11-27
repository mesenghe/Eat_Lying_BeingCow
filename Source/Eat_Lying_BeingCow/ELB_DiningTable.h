// 끼니마다 음식 4개를 올려 두는 식탁. 음식 자리를 채우고 비우는 일과, 클릭한 부위가 어느 음식 자리인지 판별하는 일을 책임진다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_RoomObject.h"
#include "ELB_DiningTable.generated.h"

class UPrimitiveComponent;
class UStaticMeshComponent;

// 맵에는 이 클래스를 부모로 만든 BP_Table을 배치한다. 음식 자리의 메시와 위치는 Blueprint에서 정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_DiningTable : public AELB_RoomObject
{
	GENERATED_BODY()

public:
	// 음식 자리 4개를 만든다.
	AELB_DiningTable();

	// 음식 자리 4개를 모두 채워 보이게 한다.
	void ServeAllFoods();

	// 음식 자리 4개를 모두 비운다.
	void ClearAllFoods();

	// 클릭으로 맞은 컴포넌트가 음식 자리이면 그 번호(0~3)를, 아니면 INDEX_NONE을 돌려준다.
	int32 FindFoodSlotIndex(const UPrimitiveComponent* Component) const;

	// 해당 음식 자리에 아직 음식이 남아 있는지 돌려준다.
	bool IsFoodServed(int32 SlotIndex) const;

	// 해당 음식 자리를 비운다. 먹은 음식은 보이지 않고 클릭도 되지 않는다.
	void RemoveFood(int32 SlotIndex);

	// 아직 음식이 남아 있는 음식 자리 번호 목록을 돌려준다.
	TArray<int32> GetServedFoodSlotIndices() const;

	// 음식 자리 개수(4)를 돌려준다.
	int32 GetFoodSlotCount() const;

	// 음식 자리에 지정된 메시 이름(예: Sphere)을 돌려준다. 음식 메시가 생기기 전까지 화면에서 자리를 구분하는 데 쓴다.
	FString GetFoodSlotShapeName(int32 SlotIndex) const;

private:
	// 음식 자리 컴포넌트 하나를 만들고 클릭·길찾기 설정을 한다.
	UStaticMeshComponent* CreateFoodSlot(FName SlotName);

	// 음식 자리 4개를 번호 순서대로 돌려준다.
	TArray<UStaticMeshComponent*, TInlineAllocator<4>> GetFoodSlots() const;

	// 해당 음식 자리를 채우거나 비운다.
	void SetFoodServed(int32 SlotIndex, bool bServed);

	// 음식 자리 1~4. 메시와 식탁 위 위치는 Blueprint에서 지정한다.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot1;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot2;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot3;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot4;
};
