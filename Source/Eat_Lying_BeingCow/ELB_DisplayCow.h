// 결과 소 외형을 보여 주는 표시용 액터. 기본 소 메시 하나에 소 데이터(DT_Cows)의 머티리얼, 품종 파츠, 크기 배율을 조합해 표시한다.

#pragma once

#include "CoreMinimal.h"
#include "ELB_GameTypes.h"
#include "GameFramework/Actor.h"
#include "ELB_DisplayCow.generated.h"

class UCameraComponent;
class UDataTable;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

// BP_ELB_DisplayCow의 부모 클래스. 기본 소 메시, 털 슬롯 기준 머티리얼, 소 데이터 테이블은 Blueprint의 Class Defaults에서 지정한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_DisplayCow : public AActor
{
	GENERATED_BODY()

public:
	// 루트, 크기 조절 루트, 기본 소 메시, 미리보기용 카메라 컴포넌트를 만든다.
	AELB_DisplayCow();

	// 에디터 뷰포트에서도 Category를 바꾸면 해당 소 외형을 바로 보여 준다.
	virtual void OnConstruction(const FTransform& Transform) override;

	// 지정한 계열의 소 데이터를 찾아 외형(머티리얼·품종 파츠·크기)을 적용한다. 적용했으면 true.
	UFUNCTION(BlueprintCallable, Category = "Cow")
	bool SetCowCategory(EELB_CowCategory InCategory);

	// 1위·2위 계열 소 데이터를 찾아 좌우 반반 섞인 잡종소 외형을 적용한다. 적용했으면 true.
	UFUNCTION(BlueprintCallable, Category = "Cow")
	bool SetHybridCategories(EELB_CowCategory PrimaryCategory, EELB_CowCategory SecondaryCategory);

	// 잡종소를 돌린 뒤 반반 경계를 지금 방향에 맞춘다. 잡종소가 아니면 아무 일도 하지 않는다.
	void RefreshHybridSplit();

	// 지정한 계열 소의 모양(품종 파츠·크기)에 황금빛 외형을 적용한다. 적용했으면 true.
	UFUNCTION(BlueprintCallable, Category = "Cow")
	bool SetGoldenCategory(EELB_CowCategory TargetCategory);

	// 소 데이터 한 행의 외형을 그대로 이 액터에 입힌다.
	void ApplyCowRow(const FELB_CowRow& Row);

	// 현재 잡종소 외형이 적용되어 있는지 돌려준다(자동 검증용).
	bool IsHybridAppearance() const { return bIsHybrid; }

	// 현재 황금소 외형이 적용되어 있는지 돌려준다(자동 검증용).
	bool IsGoldenAppearance() const { return bIsGolden; }

	// 현재 적용된 소 계열을 돌려준다.
	UFUNCTION(BlueprintPure, Category = "Cow")
	EELB_CowCategory GetCowCategory() const { return Category; }

	// 현재 붙어 있는 품종 파츠 컴포넌트 수(자동 검증용).
	int32 GetActivePartCount() const { return PartComponents.Num(); }

	// 기본 소 메시에 적용된 털·가죽 머티리얼을 돌려준다(자동 검증용).
	UMaterialInterface* GetAppliedCoatMaterial() const;

	// 적용된 몸 크기 배율을 돌려준다(자동 검증용).
	float GetAppliedBodyScale() const;

protected:
	// 게임에서 스폰됐을 때 지정된 Category의 소 외형을 적용한다.
	virtual void BeginPlay() override;

private:
	// 이전에 붙였던 품종 파츠 컴포넌트를 모두 지운다.
	void ClearPartComponents();

	// 소 데이터 테이블(없으면 게임 모드)에서 지정한 계열의 행을 찾는다.
	const FELB_CowRow* FindCowRow(EELB_CowCategory InCategory) const;

	UPROPERTY(VisibleAnywhere, Category = "Cow")
	TObjectPtr<USceneComponent> SceneRoot;

	// 발바닥(Z=0)을 기준으로 소 전체 크기 배율(BodyScale)을 적용하는 루트.
	UPROPERTY(VisibleAnywhere, Category = "Cow")
	TObjectPtr<USceneComponent> VisualRoot;

	// 모든 품종이 공유하는 기본 소 몸통·머리·다리 메시.
	UPROPERTY(VisibleAnywhere, Category = "Cow")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	// 품종과 무관하게 유지되는 눈·주둥이·콧구멍·발굽 메시.
	UPROPERTY(VisibleAnywhere, Category = "Cow")
	TObjectPtr<UStaticMeshComponent> DetailMesh;

	// 확인용 명령(ELB.PreviewCow)에서 소를 가까이 비출 때만 쓰는 카메라. 평소에는 비활성이다.
	UPROPERTY(VisibleAnywhere, Category = "Cow")
	TObjectPtr<UCameraComponent> PreviewCamera;

	// 기본 소 정적 메시(SM_ELB_CowBase).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> BaseCowMesh;

	// 기본 소 세부(눈·코·발굽) 정적 메시(SM_ELB_CowDetails).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> DetailCowMesh;

	// 품종 파츠 중 소의 털·가죽 머티리얼을 따라가야 하는 슬롯의 기준 머티리얼(M_ELB_CowCoat).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> CoatSlotMaterial;

	// 황금소 결과일 때 몸통과 품종 파츠 전체에 입히는 황금빛 머티리얼(M_ELB_GoldenCow).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> GoldenMaterial;

	// 잡종소 기본 몸통의 좌우 반반 색·무늬 머티리얼(M_ELB_HybridCoat).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> HybridCoatMaterial;

	// 잡종소 털 계열 품종 파츠를 좌·우 절반만 남기는 마스크 머티리얼(M_ELB_HybridSideCoat).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> HybridSideCoatMaterial;

	// 잡종소 버텍스 색 품종 파츠(뿔·갈기·젖통 등)를 좌·우 절반만 남기는 마스크 머티리얼(M_ELB_HybridSideVertex).
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> HybridSideVertexMaterial;

	// 에디터 미리보기와 단독 스폰에서 읽을 소 데이터 테이블(DT_Cows). 비어 있으면 실행 중 게임 모드에서 찾는다.
	UPROPERTY(EditAnywhere, Category = "Data")
	TObjectPtr<UDataTable> CowTable;

	// 표시할 소 계열. 에디터 Details에서 바꾸면 뷰포트 외형이 바로 바뀐다.
	UPROPERTY(EditAnywhere, Category = "Cow")
	EELB_CowCategory Category = EELB_CowCategory::Dairy;

	// 현재 품종에 맞춰 동적으로 붙인 파츠 메시 컴포넌트 목록.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PartComponents;

	// 게임 모드에서 행을 복사해 쓸 때 임시 보관용.
	mutable FELB_CowRow CachedFallbackRow;

	bool bIsHybrid = false;
	bool bIsGolden = false;
	EELB_CowCategory SecondHybridCategory = EELB_CowCategory::Dairy;
};
