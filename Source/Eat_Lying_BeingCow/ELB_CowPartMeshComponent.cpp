#include "ELB_CowPartMeshComponent.h"

#include "ELB_GameMode.h"
#include "Engine/World.h"

UELB_CowPartMeshComponent::UELB_CowPartMeshComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);
}

void UELB_CowPartMeshComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>())
	{
		SetHiddenInGame(GameMode->GetCowPartStage() <= static_cast<int32>(Part));
		GameMode->OnCowPartGrown.AddDynamic(this, &ThisClass::HandleCowPartGrown);
	}
}

void UELB_CowPartMeshComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AELB_GameMode* GameMode = GetWorld()->GetAuthGameMode<AELB_GameMode>())
	{
		GameMode->OnCowPartGrown.RemoveDynamic(this, &ThisClass::HandleCowPartGrown);
	}
	Super::EndPlay(EndPlayReason);
}

void UELB_CowPartMeshComponent::HandleCowPartGrown(EELB_CowPart GrownPart, int32 Stage)
{
	if (GrownPart == Part)
	{
		SetHiddenInGame(false);
	}
}
