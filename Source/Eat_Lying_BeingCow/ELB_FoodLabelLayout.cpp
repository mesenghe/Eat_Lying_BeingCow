#include "ELB_FoodLabelLayout.h"

// 방향의 큰 축을 1로 맞추면 그 축에서는 이름표 전체가 음식 테두리 밖에 놓인다. 화면 좌표는 아래쪽이 +Y다.
TArray<ELB_FoodLabelLayout::FPlacement> ELB_FoodLabelLayout::Place(const TArray<FBox2D>& FoodAreas)
{
	FVector2D GroupCenter = FVector2D::ZeroVector;
	for (const FBox2D& Area : FoodAreas)
	{
		GroupCenter += Area.GetCenter() / FoodAreas.Num();
	}

	TArray<FPlacement> Placements;
	for (const FBox2D& Area : FoodAreas)
	{
		FVector2D Direction = Area.GetCenter() - GroupCenter;
		const double LongAxis = FMath::Max(FMath::Abs(Direction.X), FMath::Abs(Direction.Y));
		// 음식이 하나뿐이거나 정확히 가운데면 바깥쪽이 없으므로 위로 보낸다.
		Direction = LongAxis > UE_KINDA_SMALL_NUMBER ? Direction / LongAxis : FVector2D(0.0, -1.0);

		FPlacement& Placement = Placements.AddDefaulted_GetRef();
		Placement.Anchor = Area.GetCenter() + Direction * Area.GetExtent();
		Placement.Pivot = (FVector2D(1.0, 1.0) - Direction) * 0.5;
	}
	return Placements;
}
