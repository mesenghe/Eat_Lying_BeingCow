// 9끼 종료 후 3일차 밤 조명 전환과 판정 결과 외형(소·반인반소·사람 그대로) 변신 연출을 진행하고, 끝나면 결과 카드 표시를 알린다.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ELB_CowJudge.h"
#include "ELB_TransformComponent.generated.h"

class ACameraActor;
class AELB_DisplayCow;
class APointLight;
class USceneComponent;
class USoundBase;

UCLASS(ClassGroup = (ELB))
class EAT_LYING_BEINGCOW_API UELB_TransformComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// 매 프레임 조명 보간과 탄성 크기 연출을 진행할 수 있도록 Tick을 준비한다.
	UELB_TransformComponent();

	// 연출 단계별 시간과 조명·크기 변화를 갱신한다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 지정한 판정 결과로 3일차 밤 변신 연출을 시작한다.
	void PlaySequence(const FELB_JudgeResult& InResult);

	// 현재 변신 연출이 진행 중인지 돌려준다.
	bool IsSequencePlaying() const { return Step == EStep::NightLeadIn || Step == EStep::RevealHold; }

	// 변신으로 스폰된 표시용 소 액터(소 결과가 아니면 nullptr).
	AELB_DisplayCow* GetSpawnedCow() const { return SpawnedCow; }

	// 결과를 구경할 때 변신한 소(사람·반인반소면 캐릭터)를 좌우로 돌린다. 연출이 끝난 뒤에만 돈다.
	void RotateResult(float DeltaYaw);

	// 변신 순간(펑 하고 외형이 바뀌는 시점)에 불린다. 09-3 사운드 연결 지점이다.
	FSimpleMulticastDelegate OnTransformMoment;

	// 변신 연출이 모두 끝나 결과 카드를 띄울 시점에 불린다.
	FSimpleMulticastDelegate OnSequenceFinished;

protected:
	// 게임 모드의 판 종료 알림에 연결한다.
	virtual void BeginPlay() override;

	// 연출 중 만든 임시 액터와 알림 연결을 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EStep : uint8
	{
		Idle,
		NightLeadIn,	// 밤 분위기로 어두워지며 변신을 준비하는 구간
		RevealHold,		// 변신 순간 이후 결과 외형을 보여 주는 구간
		Done
	};

	// 게임 모드가 9끼 판정을 마치면 자동으로 연출을 시작한다.
	void HandleRunFinished();

	// 방 조명을 밤 분위기로 바꾸고 무대 조명과 연출 카메라를 준비한다.
	void SetupNightStage();

	// 변신 순간에 판정 결과에 맞춰 캐릭터를 소로 바꾸거나 사람·반인반소 모습을 확정한다.
	void TriggerTransformation();

	// 연출 중 만든 소·조명·카메라를 정리한다.
	void CleanupStageActors();

	// 밤이 내려앉고 변신 순간이 오기까지의 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Transform", meta = (ClampMin = "0.1"))
	float NightLeadInSeconds = 0.9f;

	// 변신 직후 탄성 있게 커졌다 자리 잡는 연출 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Transform", meta = (ClampMin = "0.05"))
	float PopDurationSeconds = 0.35f;

	// 변신 순간부터 결과 카드가 열리기 전까지 외형을 보여 주는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Transform", meta = (ClampMin = "0.2"))
	float PostTransformHoldSeconds = 1.5f;

	// 3일차 밤 태양/달빛 세기와 색.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting", meta = (ClampMin = "0.0"))
	float NightDirectionalIntensity = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor NightDirectionalColor = FLinearColor(0.16f, 0.26f, 0.62f);

	// 3일차 밤 하늘광 세기와 색.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting", meta = (ClampMin = "0.0"))
	float NightSkyIntensity = 0.18f;

	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor NightSkyColor = FLinearColor(0.10f, 0.16f, 0.38f);

	// 밤 방 안에서 변신 대상을 비추는 보조 조명 세기와 색.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting", meta = (ClampMin = "0.0"))
	float StageLightIntensity = 1800.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	FLinearColor StageLightColor = FLinearColor(1.0f, 0.92f, 0.82f);

	// 변신 연출 카메라의 고정 노출 값. 클수록 밝다.
	UPROPERTY(EditDefaultsOnly, Category = "Lighting")
	float NightExposureBias = 1.0f;

	// 변신 순간에 재생할 효과음 자리(실제 사운드 에셋 연결은 09-3).
	UPROPERTY(EditDefaultsOnly, Category = "Sound")
	TObjectPtr<USoundBase> TransformSound;

	EStep Step = EStep::Idle;
	float StepElapsed = 0.0f;
	FELB_JudgeResult ActiveResult;
	FVector StageFloorLocation = FVector(-60.0f, -120.0f, 0.0f);
	float StageFacingYaw = -135.0f;

	UPROPERTY(Transient)
	TObjectPtr<AELB_DisplayCow> SpawnedCow;

	UPROPERTY(Transient)
	TObjectPtr<APointLight> StageLight;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> StageCamera;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> PopTargetComponent;

	FVector PopFinalScale = FVector::OneVector;
};
