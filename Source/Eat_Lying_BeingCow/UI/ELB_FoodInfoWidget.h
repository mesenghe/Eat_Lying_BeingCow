// 음식에 마우스를 올리면 커서 옆에 뜨는 정보 상자: 음식 이름과 나라마다 국기·나라 이름. 클릭은 통과시킨다.
// 음식 그림·국기를 찾는 도우미(ELB_FoodVisuals)는 음식 도감과 먹은 음식 목록도 함께 쓴다.

#pragma once

#include "CoreMinimal.h"
#include "../ELB_GameTypes.h"
#include "Blueprint/UserWidget.h"
#include "ELB_FoodInfoWidget.generated.h"

class AELB_HUD;
class UImage;
class UTexture2D;
class UVerticalBox;
class UWidgetTree;

namespace ELB_FoodVisuals
{
	// 계열의 국기(유제품·히말라야는 기호) 그림. 없으면 nullptr.
	EAT_LYING_BEINGCOW_API UTexture2D* LoadFlag(EELB_CowCategory Category);

	// 음식 그림. 없으면 nullptr.
	EAT_LYING_BEINGCOW_API UTexture2D* LoadFood(FName FoodRowName);

	// 계열의 나라 이름(지금 언어).
	EAT_LYING_BEINGCOW_API FText GetCountryName(EELB_CowCategory Category);

	// 정한 크기로 보이는 그림 위젯을 만든다.
	UImage* MakeImage(UWidgetTree& Tree, UTexture2D* Texture, const FVector2D& Size);
}

UCLASS()
class EAT_LYING_BEINGCOW_API UELB_FoodInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 위젯을 만든다. 화면에는 ShowFood를 부르면 나타난다.
	static UELB_FoodInfoWidget* Create(AELB_HUD& Hud);

	// 음식 이름과 나라를 채우고 커서 옆에 보여 준다. 같은 음식이면 위치만 옮긴다.
	void ShowFood(FName FoodRowName, const FELB_FoodRow& Food, const FVector2D& MousePosition, const FVector2D& ViewportSize);

	// 감춘다.
	void HideFood();

private:
	TWeakObjectPtr<AELB_HUD> OwnerHud;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Content;

	FName ShownRowName;
};
