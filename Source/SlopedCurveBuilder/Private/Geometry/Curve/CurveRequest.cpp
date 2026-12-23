#include "Geometry/Curve/CurveRequest.h"
#include "Geometry/Common/BuildLimits.h"

FQuat FCurveRequest::TurnIntoPlace() const
{
	if (FormsArch())
	{
		return FQuat(FVector::CrossProduct(Direction(), FVector::UpVector).GetSafeNormal(), UE_DOUBLE_HALF_PI);
	}
	switch (Placement)
	{
	case ECurvePlacement::HorizontalLeft:
		return FQuat(Direction(), UE_DOUBLE_HALF_PI);
	case ECurvePlacement::HorizontalRight:
		return FQuat(Direction(), -UE_DOUBLE_HALF_PI);
	default:
		return FQuat::Identity;
	}
}

EBuildProblem FCurveRequest::TooShortProblem() const
{
	if (IsHorizontal())
	{
		return EBuildProblem::SidewaysCurveTooShort;
	}
	return FormsArch() ? EBuildProblem::ArchTooNarrow : EBuildProblem::CurveTooShort;
}

bool FCurveRequest::IsWithinLimits() const
{
	const bool bUsableBend = FBuildLimits::IsCountWithin(BendInPieces, FBuildLimits::MaxBendInPieces);
	const bool bUsableReach = ReachInPieces >= BendInPieces && ReachInPieces <= FBuildLimits::MaxLengthInPieces;
	const bool bKnownPlacement = Placement <= ECurvePlacement::HorizontalRight;
	return IsStartWithinLimits() && bUsableBend && bUsableReach && FBuildLimits::IsFiniteWithin(EndDrop, FBuildLimits::MaxEndDrop) && bKnownPlacement;
}

bool FCurveRequest::operator==(const FCurveRequest &Other) const
{
	return HasSameStartAs(Other) && ReachInPieces == Other.ReachInPieces && BendInPieces == Other.BendInPieces && FMath::IsNearlyEqual(EndDrop, Other.EndDrop, 0.01) && bBendsBackOver == Other.bBendsBackOver && bOpensDown == Other.bOpensDown && Placement == Other.Placement;
}

FArchive &operator<<(FArchive &Archive, FCurveRequest &Request)
{
	Request.SerializeStart(Archive);
	Archive << Request.ReachInPieces;
	Archive << Request.BendInPieces;
	Archive << Request.EndDrop;
	Archive << Request.bBendsBackOver;
	Archive << Request.bOpensDown;
	uint8 PlacementByte = static_cast<uint8>(Request.Placement);
	Archive << PlacementByte;
	Request.Placement = static_cast<ECurvePlacement>(PlacementByte);
	return Archive;
}
