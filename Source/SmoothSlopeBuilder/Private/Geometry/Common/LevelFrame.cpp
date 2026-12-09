#include "Geometry/Common/LevelFrame.h"

#include "Geometry/Common/LevelDirections.h"

FLevelFrame FLevelFrame::Turning(const FVector& Origin, const FVector& Along, double TurnSign)
{
	FLevelFrame Frame;
	Frame.Origin = Origin;
	Frame.Along = Along;
	Frame.Inward = FLevelDirections::RightOf(Along) * TurnSign;
	Frame.AlongYawDegrees = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X));
	Frame.TurnSign = TurnSign;
	return Frame;
}

FVector FLevelFrame::Locate(const FVector2D& Point) const
{
	return Origin + Along * Point.X + Inward * Point.Y;
}

FTransform FLevelFrame::Place(const FVector2D& Centre, double Heading, double Length, double PieceLength) const
{
	const FRotator Rotation(0.0, AlongYawDegrees + TurnSign * FMath::RadiansToDegrees(Heading), 0.0);
	return FTransform(Rotation.Quaternion(), Locate(Centre), FVector(Length / PieceLength, 1.0, 1.0));
}
