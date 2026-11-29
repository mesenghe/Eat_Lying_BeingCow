// 원룸의 클릭 가능한 가구(식탁, 침대, 소파)가 공통으로 갖는 외형, 캐릭터 도착 지점, 누울 수 있는 가구인지 여부와 누울 자리를 책임진다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ELB_RoomObject.generated.h"

class UArrowComponent;
class USceneComponent;
class UStaticMeshComponent;

// 맵에 직접 놓지 않고, 이 클래스를 부모로 만든 Blueprint(BP_Table 등)를 배치한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_RoomObject : public AActor
{
	GENERATED_BODY()

public:
	// 가구의 컴포넌트 구성을 만든다. 실제 메시와 도착 지점 위치는 Blueprint에서 정한다.
	AELB_RoomObject();

	// 이 가구를 클릭했을 때 캐릭터가 걸어갈 월드 위치를 돌려준다.
	FVector GetArrivalLocation() const;

	// 침대·소파처럼 클릭하면 눕기로 처리되는 가구인지 돌려준다.
	bool CanLieDown() const { return bCanLieDown; }

	// 캐릭터가 누울 때 몸 중심이 올 위치와 머리 방향(+X). 눕기 가구에서만 쓴다.
	FTransform GetLieTransform() const;

	// 가구 외형·충돌 메시 컴포넌트를 돌려준다.
	const UStaticMeshComponent* GetMeshComponent() const { return Mesh; }

private:
	// 켜 두면 이 가구를 클릭할 때 눕기로 처리한다. 침대·소파 Blueprint의 Class Defaults에서 켠다.
	UPROPERTY(EditDefaultsOnly, Category = "Room Object")
	bool bCanLieDown = false;

	// 메시와 도착 지점을 따로 옮길 수 있게 묶어 주는 기준 컴포넌트.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	// 가구 외형이자 클릭과 길막기에 쓰는 충돌체. 사용할 메시는 Blueprint에서 지정한다.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 캐릭터가 멈출 위치. 에디터에서 화살표로 보이며 가구 바깥 바닥 위에 둔다.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> ArrivalPoint;

	// 누울 자리. 가구 윗면 가운데에 두고 화살표를 머리 쪽으로 향하게 한다. 눕기 가구만 쓴다.
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UArrowComponent> LiePoint;
};
