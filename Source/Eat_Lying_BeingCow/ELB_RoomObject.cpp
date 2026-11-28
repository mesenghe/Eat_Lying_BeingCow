#include "ELB_RoomObject.h"

#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"

// 가구의 컴포넌트를 만들고 클릭과 길찾기에 필요한 충돌을 설정한다.
AELB_RoomObject::AELB_RoomObject()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootScene->SetMobility(EComponentMobility::Static);
	SetRootComponent(RootScene);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootScene);
	Mesh->SetMobility(EComponentMobility::Static);
	// 커서 판정(Visibility)과 캐릭터 이동을 모두 막아야 클릭되고 통과되지 않는다.
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	ArrivalPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ArrivalPoint"));
	ArrivalPoint->SetupAttachment(RootScene);
	ArrivalPoint->SetMobility(EComponentMobility::Static);

	LiePoint = CreateDefaultSubobject<UArrowComponent>(TEXT("LiePoint"));
	LiePoint->SetupAttachment(RootScene);
	LiePoint->SetMobility(EComponentMobility::Static);
	LiePoint->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	LiePoint->SetArrowColor(FLinearColor(0.2f, 0.6f, 1.0f));
}

FTransform AELB_RoomObject::GetLieTransform() const
{
	return LiePoint->GetComponentTransform();
}

// 도착 지점 화살표의 현재 월드 위치를 돌려준다.
FVector AELB_RoomObject::GetArrivalLocation() const
{
	return ArrivalPoint->GetComponentLocation();
}
