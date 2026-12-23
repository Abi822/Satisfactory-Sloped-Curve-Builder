#include "Pieces/SupportEdgePiece.h"

namespace SupportEdgePiece
{
	constexpr double LiftAboveTop = 1.0;
}

FTransform FSupportEdgePiece::LyingAhead(const FSupportEdge &Edge, const FVector &PathDirection, const FPieceSize &Size)
{
	return LyingAt(Edge, PathDirection, 1.0, Size);
}

FTransform FSupportEdgePiece::LyingBehind(const FSupportEdge &Edge, const FVector &PathDirection, const FPieceSize &Size)
{
	return LyingAt(Edge, PathDirection, -1.0, Size);
}

FTransform FSupportEdgePiece::LyingAt(const FSupportEdge &Edge, const FVector &PathDirection, double AheadSign, const FPieceSize &Size)
{
	const double TiltCos = FMath::Cos(Edge.Tilt);
	const double TiltSin = FMath::Sin(Edge.Tilt);
	const FVector AlongTop = PathDirection * TiltCos - FVector::UpVector * TiltSin;
	const FVector TopNormal = FVector::UpVector * TiltCos + PathDirection * TiltSin;
	const FVector Centre = Edge.TopEdge + AlongTop * (AheadSign * 0.5 * Size.ClampedLength()) - TopNormal * (0.5 * Size.ClampedThickness() - SupportEdgePiece::LiftAboveTop);
	return FTransform(FRotationMatrix::MakeFromXZ(AlongTop, TopNormal).ToQuat(), Centre);
}

FTransform FSupportEdgePiece::StandingUp(const FSnappedEdge &Edge, const FPieceSize &Size)
{
	const FQuat FacingOutward = FRotationMatrix::MakeFromXZ(FVector::UpVector, -Edge.Outward).ToQuat();
	return FTransform(FacingOutward, Edge.CentreOfPiece(EStartPose::Upright, Size));
}
