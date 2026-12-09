#include "Pieces/SupportEdgePiece.h"

namespace SupportEdgePiece
{
	constexpr double LiftAboveTop = 1.0;
}

FTransform FSupportEdgePiece::Lying(const FSupportEdge& Edge, const FVector& PathDirection, bool bAheadOfEdge, const FPieceSize& Size)
{
	const double TiltCos = FMath::Cos(Edge.Tilt);
	const double TiltSin = FMath::Sin(Edge.Tilt);
	const FVector AlongTop = PathDirection * TiltCos - FVector::UpVector * TiltSin;
	const FVector TopNormal = FVector::UpVector * TiltCos + PathDirection * TiltSin;
	const FVector AwayFromEdge = bAheadOfEdge ? AlongTop : -AlongTop;
	const FVector Centre = Edge.TopEdge
		+ AwayFromEdge * (0.5 * Size.ClampedLength())
		- TopNormal * (0.5 * Size.ClampedThickness() - SupportEdgePiece::LiftAboveTop);
	return FTransform(FRotationMatrix::MakeFromXZ(AlongTop, TopNormal).ToQuat(), Centre);
}

FTransform FSupportEdgePiece::StandingUp(const FSupportEdge& Edge, const FVector& PathDirection, double UprightInset, const FPieceSize& Size)
{
	const FVector Centre = Edge.TopEdge
		- PathDirection * UprightInset
		+ FVector::UpVector * (0.5 * Size.ClampedLength() + SupportEdgePiece::LiftAboveTop);
	return FTransform(FRotationMatrix::MakeFromXZ(FVector::UpVector, -PathDirection).ToQuat(), Centre);
}
