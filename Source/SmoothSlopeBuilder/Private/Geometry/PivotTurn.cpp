#include "Geometry/PivotTurn.h"

FTransform FPivotTurn::Apply(const FTransform& Transform, const FVector& Pivot, const FQuat& Turn)
{
	return FTransform(Turn * Transform.GetRotation(), Pivot + Turn.RotateVector(Transform.GetLocation() - Pivot), Transform.GetScale3D());
}
