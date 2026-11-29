// 끼니마다 음식 4개를 로우폴리 3D 음식 메시와 이름표로 올려 두는 식탁. 음식 자리를 채우고 비우는 일과, 클릭한 부위가 어느 음식 자리인지 판별하는 일을 책임진다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"
#include "ELB_RoomObject.h"
#include "ELB_DiningTable.generated.h"

class AActor;
class IConsoleObject;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWidgetComponent;

// 맵에는 이 클래스를 부모로 만든 BP_Table을 배치한다. 기본 접시 메시와 음식 자리 위치는 Blueprint에서 정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_DiningTable : public AELB_RoomObject
{
	GENERATED_BODY()

public:
	// 음식 자리 4개(3D 음식 메시 컴포넌트와 이름표)를 만든다.
	AELB_DiningTable();

	virtual void OnConstruction(const FTransform& Transform) override;

	// 뽑힌 음식 데이터의 3D 메시와 이름으로 음식 자리를 채워 보이게 한다.
	void ServeFoods(const TArray<const FELB_FoodRow*>& Foods);

	// 음식 자리 4개를 모두 보이게 한다.
	void ServeAllFoods();

	// 음식 자리 4개를 모두 비운다.
	void ClearAllFoods();

	// 클릭으로 맞은 컴포넌트가 음식 자리이면 그 번호(0~3)를, 아니면 INDEX_NONE을 돌려준다.
	int32 FindFoodSlotIndex(const UPrimitiveComponent* Component) const;

	// 해당 음식 자리에 아직 음식이 남아 있는지 돌려준다.
	bool IsFoodServed(int32 SlotIndex) const;

	// 해당 음식 자리를 비운다. 먹은 음식은 3D 메시와 이름표가 사라지고 클릭되지 않는다.
	void RemoveFood(int32 SlotIndex);

	// 아직 음식이 남아 있는 음식 자리 번호 목록을 돌려준다.
	TArray<int32> GetServedFoodSlotIndices() const;

	// 음식 자리 개수(4)를 돌려준다.
	int32 GetFoodSlotCount() const;

	// 해당 음식 자리에 올려 둔 3D 음식 정적 메시를 돌려준다(자동 테스트·확인용).
	const UStaticMesh* GetServedFoodMesh(int32 SlotIndex) const;

	// 해당 음식 자리에 지정된 이름표 문구를 돌려준다(자동 테스트·확인용).
	FText GetServedFoodLabel(int32 SlotIndex) const;

	const UStaticMesh* GetDefaultPlateMesh() const { return DefaultPlateMesh; }

	// 지금 카메라에서 본 음식 위치에 맞춰 이름표를 식탁 바깥쪽으로 펼친다. 시점이 바뀌면 다시 부른다.
	void ArrangeFoodLabels();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UStaticMeshComponent* CreateFoodSlot(FName SlotName);
	UWidgetComponent* CreateFoodLabel(FName LabelName, UStaticMeshComponent* ParentSlot);

	TArray<UStaticMeshComponent*, TInlineAllocator<4>> GetFoodSlots() const;
	TArray<UWidgetComponent*, TInlineAllocator<4>> GetFoodLabels() const;

	void ApplyAppearanceDefaults();
	void ApplySlotFoodVisual(int32 SlotIndex, const FELB_FoodRow* Food);
	void SetFoodServed(int32 SlotIndex, bool bServed);


#if !UE_BUILD_SHIPPING
	void HandlePreviewFoodsCommand(const TArray<FString>& Args);
	void ClearPreviewStage();

	IConsoleObject* PreviewFoodsCommand = nullptr;
	TWeakObjectPtr<AActor> PreviewStageActor;
#endif

	// 에디터 미리보기나 음식 메시가 비어 있을 때 자리에 놓는 기본 접시 정적 메시.
	UPROPERTY(EditDefaultsOnly, Category = "Food Look")
	TObjectPtr<UStaticMesh> DefaultPlateMesh;

	// 음식 자리 1~4(끼니마다 뽑힌 3D 음식 메시 표시). 식탁 위 위치는 Blueprint에서 지정한다.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot1;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot2;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot3;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FoodSlot4;

	// 각 음식 자리 바깥쪽에 띄우는 음식 이름표 위젯 컴포넌트 1~4.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UWidgetComponent> FoodLabel1;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UWidgetComponent> FoodLabel2;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UWidgetComponent> FoodLabel3;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UWidgetComponent> FoodLabel4;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> AppliedMeshes;

	TArray<FText> AppliedLabels;
};
