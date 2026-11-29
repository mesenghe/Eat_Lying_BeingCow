// 식탁 음식들이 화면에서 차지하는 영역을 받아, 음식을 가리지 않게 바깥쪽으로 펼친 이름표 자리를 계산한다.

#pragma once

#include "CoreMinimal.h"

namespace ELB_FoodLabelLayout
{
	// 이름표 하나의 자리. Anchor는 화면 좌표, Pivot은 이름표 안에서 Anchor에 닿는 점(0~1)이다.
	struct FPlacement
	{
		FVector2D Anchor = FVector2D::ZeroVector;
		FVector2D Pivot = FVector2D(0.5, 1.0);
	};

	// 음식 영역들의 중심에서 바깥으로 향하는 쪽의 테두리에 이름표를 붙인다. 이름표는 자기 음식 영역과 겹치지 않는다.
	EAT_LYING_BEINGCOW_API TArray<FPlacement> Place(const TArray<FBox2D>& FoodAreas);
}
