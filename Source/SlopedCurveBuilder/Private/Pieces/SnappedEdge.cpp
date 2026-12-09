#include "Pieces/SnappedEdge.h"
#include "Pieces/BuildPiece.h"

namespace SnappedEdgeLimits
{
	constexpr double HeightTolerance = 10.0;
	constexpr double LargestInset = 200.0;
	constexpr double SmallestUpright = 0.99;
}

TOptional<FSnappedEdge> FSnappedEdge::On(const FAimedSupport& Support, const TOptional<FTransform>& VanillaWall, double ExtentAlongEdge, const FBuildPiece& Piece)
{
	if (VanillaWall)
	{
		if (TOptional<FSnappedEdge> Snapped = UnderVanillaWall(Support, *VanillaWall))
		{
			return Snapped;
		}
	}
	return NearAim(Support, ExtentAlongEdge, Piece);
}

FSnappedEdge FSnappedEdge::MovedBy(const FVector& Nudge) const
{
	FSnappedEdge Moved = *this;
	Moved.Edge.TopEdge += Nudge;
	return Moved;
}

FVector FSnappedEdge::CentreOfPiece(EStartPose Pose, const FPieceSize& Size) const
{
	if (Pose == EStartPose::Flat)
	{
		return Edge.TopEdge + Outward * (0.5 * Size.ClampedLength()) - FVector::UpVector * (0.5 * Size.ClampedThickness());
	}
	const double StandingHeight = Pose == EStartPose::Upright ? Size.ClampedLength() : Size.ClampedWidth();
	return Edge.TopEdge - Outward * UprightInset + FVector::UpVector * (0.5 * StandingHeight);
}

TOptional<FSnappedEdge> FSnappedEdge::UnderVanillaWall(const FAimedSupport& Support, const FTransform& VanillaWall)
{
	const FVector Facing = FLevelDirections::LevelPart(VanillaWall.GetUnitAxis(EAxis::X));
	if (VanillaWall.GetUnitAxis(EAxis::Z).Z < SnappedEdgeLimits::SmallestUpright || Facing.IsNearlyZero())
	{
		return {};
	}
	const FVector WallPivot = VanillaWall.GetLocation();
	const FVector Outward = FVector::DotProduct(WallPivot - Support.GetLocation(), Facing) >= 0.0 ? Facing : -Facing;
	TOptional<FSupportEdge> Edge = Support.EdgeFacing(Outward, true);
	if (!Edge)
	{
		return {};
	}
	const FVector AlongEdge = FLevelDirections::RightOf(Outward);
	Edge->TopEdge += AlongEdge * FVector::DotProduct(WallPivot - Edge->TopEdge, AlongEdge);
	const double UprightInset = FVector::DotProduct(Edge->TopEdge - WallPivot, Outward);
	const bool bStandsOnEdge = FMath::Abs(WallPivot.Z - Edge->TopEdge.Z) <= SnappedEdgeLimits::HeightTolerance
		&& FMath::Abs(UprightInset) <= SnappedEdgeLimits::LargestInset;
	if (!bStandsOnEdge)
	{
		return {};
	}
	return FSnappedEdge{Outward, *Edge, UprightInset};
}

TOptional<FSnappedEdge> FSnappedEdge::NearAim(const FAimedSupport& Support, double ExtentAlongEdge, const FBuildPiece& Piece)
{
	const FVector Outward = Support.LeavingDirectionNearAim();
	TOptional<FSupportEdge> Edge = Support.EdgeFacing(Outward, true);
	if (!Edge)
	{
		return {};
	}
	const FVector AlongEdge = FLevelDirections::RightOf(Outward);
	Edge->TopEdge += AlongEdge * Support.OffsetNearAimAlong(AlongEdge, ExtentAlongEdge, Piece.GetGridStep());
	return FSnappedEdge{Outward, *Edge, 0.5 * Piece.GetSize().ClampedThickness()};
}
