// 플레이어 캐릭터. 기본 도형(상자·구)을 조합한 로우폴리 몸을 만들고, 걷기·먹기·눕기 동작을 C++에서 팔다리를 움직여 보여 준다.
// 먹기·눕기 규칙은 게임 모드가 정하고, 이 클래스는 게임 모드의 알림을 받아 모습만 바꾼다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ELB_PlayerCharacter.generated.h"

class AELB_RoomObject;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// BP_ELB_PlayerCharacter의 부모 클래스. 몸에 쓸 메시·머티리얼·색은 Blueprint의 Class Defaults에서 지정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_PlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// 몸 부위 컴포넌트를 만들고 매 프레임 동작을 갱신하도록 Tick을 켠다.
	AELB_PlayerCharacter();

	// 에디터와 게임에서 몸 부위의 메시·머티리얼·색을 적용한다.
	virtual void OnConstruction(const FTransform& Transform) override;

	// 걷기 흔들림, 먹는 팔 동작, 눕기 이동을 갱신한다.
	virtual void Tick(float DeltaSeconds) override;

	// 플레이어가 클릭한 눕기 가구. 눕기가 확정되면 이 가구에 눕는다. 없으면 가장 가까운 눕기 가구를 쓴다.
	void SetLieTarget(AELB_RoomObject* Target);

	// 눕기 가구를 향해 출발하면 다음 끼니가 시작될 때까지 새 클릭 이동을 막는다.
	bool CanAcceptRoomClick() const { return Pose == EPose::Standing; }

	// 몸의 기준 컴포넌트(07-2에서 소 부위를 붙이는 자리). 머리와 몸통.
	USceneComponent* GetHeadComponent() const;
	USceneComponent* GetTorsoComponent() const;
	USceneComponent* GetBodyRootComponent() const { return BodyRoot; }

	// 3일차 밤 엔딩 무대 위치에 서 있는 자세로 세우고 지정한 방향을 보게 한다.
	void PrepareForEnding(const FVector& FloorLocation, float FacingYaw);

	// 사람 그대로 엔딩에서 돋아났던 중립 소 부위를 모두 숨긴다.
	void HideNeutralCowParts();

	// 확인용 엔딩 테스트에서 지정한 단계 수만큼 중립 소 부위를 보이게 한다.
	void ShowNeutralCowPartsUpTo(int32 StageCount);

protected:
	// 게임 모드의 먹기·눕기·끼니 시작 알림에 연결한다.
	virtual void BeginPlay() override;

	// 게임 모드 알림 연결을 끊는다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EPose : uint8
	{
		Standing,	// 서 있거나 걷는 중
		GoingToLie,	// 눕기가 확정되어 가구로 가는 중
		Lying		// 가구 위에 누워 있음
	};

	// 부모 아래에 기본 도형 부위 하나를 만든다. Size는 cm 단위 크기, Location은 부모 기준 위치다.
	UStaticMeshComponent* CreatePart(FName Name, USceneComponent* Parent, const FVector& Location, const FVector& Size);

	// 팔다리를 돌릴 관절(빈 컴포넌트)을 만든다.
	USceneComponent* CreateJoint(FName Name, USceneComponent* Parent, const FVector& Location);

	// 부위에 메시와 색을 입힌다.
	void ApplyPartLook(UStaticMeshComponent* Part, UStaticMesh* PartMesh, const FLinearColor& Color);

	void HandleFoodPicked();
	void HandleLieDownConfirmed();
	void HandleMealStarted();

	// 눕기 가구를 정하고 그 가구의 도착 지점으로 걸어간다.
	void StartGoingToLie();

	// 몸을 가구 위에 눕힌다.
	void LieDown();

	// 몸을 원래대로 세운다.
	void StandUp();

	// 자는 모습(작대기 눈)과 깬 모습(동그란 눈, 원래 몸통)을 바꾼다.
	void SetSleeping(bool bSleeping);

	// 누워 있는 동안 배가 천천히 오르내리게 몸통 두께를 바꾼다.
	void UpdateBreathing();

	// 식탁의 도착 지점까지 왔는지.
	bool IsAtTable() const;

	// 고른 음식이 있고 식탁에 도착했으면 한 개씩 먹고, 다 먹으면 게임 모드에 알린다.
	void UpdateEating(float DeltaSeconds);

	// 걷기·먹기에 따라 팔다리 각도를 정한다.
	void UpdateLimbs(float DeltaSeconds);

	// 몸 부위 전체의 기준. 누울 때 이 컴포넌트를 가구 위로 옮기고 눕힌다.
	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> BodyRoot;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Torso;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> EyeLeft;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> EyeRight;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> ShoulderLeft;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> ShoulderRight;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> ArmLeft;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> ArmRight;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> HipLeft;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<USceneComponent> HipRight;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> LegLeft;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> LegRight;

	// 몸통·팔·다리에 쓰는 상자 메시.
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> BoxMesh;

	// 머리·눈에 쓰는 구 메시.
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> BallMesh;

	// 색 파라미터 "Color"가 있는 단색 머티리얼. 부위마다 색을 바꿔 쓴다.
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> ColorMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	FLinearColor SkinColor = FLinearColor(1.0f, 0.78f, 0.62f);

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	FLinearColor ShirtColor = FLinearColor(0.2f, 0.5f, 0.9f);

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	FLinearColor PantsColor = FLinearColor(0.2f, 0.2f, 0.26f);

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	FLinearColor EyeColor = FLinearColor(0.02f, 0.02f, 0.02f);

	// 걸을 때 팔다리가 앞뒤로 흔들리는 최대 각도(도).
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "0.0", ClampMax = "80.0"))
	float WalkSwingDegrees = 35.0f;

	// 음식을 먹을 때 팔을 입으로 가져가는 동작 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "0.1"))
	float EatDuration = 0.8f;

	// 누워서 한 번 숨 쉬는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "0.2"))
	float BreathSeconds = 1.6f;

	// 숨을 들이쉴 때 몸통이 두꺼워지는 비율.
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreathAmount = 0.25f;

	// 식탁의 도착 지점에 이만큼 가까워지면 멈춰서 먹는다(cm).
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "10.0"))
	float EatArriveDistance = 60.0f;

	// 눕기 가구의 도착 지점에 이만큼 가까워지면 눕는다(cm).
	UPROPERTY(EditDefaultsOnly, Category = "Motion", meta = (ClampMin = "10.0"))
	float LieArriveDistance = 60.0f;

	UPROPERTY(Transient)
	TObjectPtr<AELB_RoomObject> LieTarget;

	EPose Pose = EPose::Standing;
	float WalkPhase = 0.0f;
	float EatTimeLeft = 0.0f;

	// 지금 먹고 있는 음식 자리. 먹는 중이 아니면 INDEX_NONE.
	int32 EatingSlotIndex = INDEX_NONE;

	// 가구로 가는 중 멈춰 있는 시간. 길이 막혀 도착하지 못해도 잠시 뒤 그 자리에서 눕게 한다.
	float StuckSeconds = 0.0f;

	// 다음 끼니에 일어날 때 로그에 남길 눕기 유지 시간.
	float LyingSeconds = 0.0f;
};
