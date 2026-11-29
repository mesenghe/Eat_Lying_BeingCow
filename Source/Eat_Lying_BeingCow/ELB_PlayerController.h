// 마우스 커서 조작을 켜고, 왼쪽 클릭한 가구의 도착 지점으로 캐릭터를 이동시킨다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ELB_PlayerController.generated.h"

class UInputAction;
class UELB_TableViewComponent;
class UInputMappingContext;

// 입력 에셋을 지정할 수 있도록 이 클래스를 부모로 만든 Blueprint를 사용한다.
UCLASS(Abstract)
class EAT_LYING_BEINGCOW_API AELB_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// 플레이 중 마우스 커서가 보이도록 기본값을 설정한다.
	AELB_PlayerController();

protected:
	// 커서 입력 모드를 켜고 입력 매핑을 등록한다.
	virtual void BeginPlay() override;

	// 왼쪽 클릭 입력을 HandleClick에 연결한다.
	virtual void SetupInputComponent() override;

private:
	// 커서 아래가 가구이면 그 가구의 도착 지점으로 이동시키고, 아니면 무시한다.
	void HandleClick();

	// 먹은 음식 목록을 펼치거나 접는다.
	void HandleToggleEatenList();

	// 식탁 가까이 보기와 음식 정보 상자.
	UPROPERTY(VisibleAnywhere, Category = "Table View")
	TObjectPtr<UELB_TableViewComponent> TableViewComponent;

	// 먹은 음식 목록을 펼치고 접는 키. Class Defaults에서 바꿀 수 있다.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	FKey EatenListKey = EKeys::Tab;

	// 왼쪽 클릭이 들어 있는 입력 매핑. Blueprint에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> ClickMappingContext;

	// 클릭 입력 액션. Blueprint에서 지정한다.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ClickAction;
};
