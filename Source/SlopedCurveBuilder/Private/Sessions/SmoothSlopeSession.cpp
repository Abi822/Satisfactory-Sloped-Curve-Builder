#include "Sessions/SmoothSlopeSession.h"
#include "Config/BuilderConfig.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/Rounding.h"
#include "Hologram/FGBuildableHologram.h"
#include "Hooks/HologramAccess.h"

namespace AimedRampLimits
{
	constexpr double SteepestTopNormal = 0.5;
	constexpr double LargestAcrossTilt = 0.01;
	constexpr double SmallestTiltDegrees = 1.0;
	constexpr double LaneTolerance = 50.0;
	constexpr double DistanceTolerance = 1.0;
}

FSlopeRequest FSmoothSlopeSession::RequestTowardsAim()
{
	RememberAimedRamp();
	FSlopeRequest Request = RequestLeaving(ExitSideTowardAim());
	Request.MaxTiltDegrees = FBuilderConfig::MaxSlopeTiltDegrees();

	FSlopeRequest OntoRamp = Request;
	if (TryEndOnAimedRamp(OntoRamp) && OntoRamp.IsWithinLimits())
	{
		return OntoRamp;
	}

	const AFGBuildableHologram *Owner = GetHologram();
	if (Owner && FHologramAccess::IsSnapKeyHeld(*Owner))
	{
		EndHeightSteps = FBuildLimits::ClampEndHeightSteps(FMath::RoundToInt((Request.StartTopHeight() - AimedEnd().Z) / FBuildLimits::EndHeightStep));
	}
	const double AimDistance = FVector::DotProduct(Request.Direction(), LevelOffsetToAim());
	const int32 AimedLength = FMath::RoundToInt(AimDistance / Piece.GetSize().ClampedLength());
	const int32 ShortestLength = EndHeightSteps != 0 ? FBuildLimits::MinTiltedLengthInPieces : 1;
	Request.LengthInPieces = FMath::Clamp(AimedLength, ShortestLength, FBuildLimits::MaxLengthInPieces);
	Request.EndDrop = EndHeightSteps * FBuildLimits::EndHeightStep;
	return Request;
}

void FSmoothSlopeSession::RememberAimedRamp()
{
	if (!IsHeldInPlace())
	{
		AimedRamp = FAimedSupport::FromHit(LastHit);
	}
}

bool FSmoothSlopeSession::TryEndOnAimedRamp(FSlopeRequest &Request) const
{
	const bool bAimsAtTop = LastHit.bBlockingHit && LastHit.ImpactNormal.Z >= AimedRampLimits::SteepestTopNormal;
	if (!bAimsAtTop || !AimedRamp || !AimedRamp->IsRamp())
	{
		return false;
	}

	const FVector Direction = Request.Direction();
	const FVector Right = FLevelDirections::RightOf(Direction);
	const bool bSlopesAcross = FMath::Abs(FVector::DotProduct(FVector(LastHit.ImpactNormal).GetSafeNormal(), Right)) > AimedRampLimits::LargestAcrossTilt;
	const FVector ToRamp = AimedRamp->GetLocation() - Request.StartPivot;
	if (bSlopesAcross || !IsRampOnALane(FVector::DotProduct(ToRamp, Right), Right))
	{
		return false;
	}

	const double PieceLength = Piece.GetSize().ClampedLength();
	const double Tilt = AimedRamp->RampTopTilt(Direction);
	const double EdgeDistance = FVector::DotProduct(ToRamp, Direction) - 0.5 * AimedRamp->SizeAlong(Direction);
	const bool bIsTilted = FMath::Abs(Tilt) >= FMath::DegreesToRadians(AimedRampLimits::SmallestTiltDegrees);
	const bool bLeavesRoom = EdgeDistance >= 1.5 * PieceLength - AimedRampLimits::DistanceTolerance;
	if (!bIsTilted || !bLeavesRoom)
	{
		return false;
	}

	const double AimDistance = FVector::DotProduct(AimPoint - Request.StartPivot, Direction);
	const double EdgeTop = AimPoint.Z - FMath::Tan(Tilt) * (EdgeDistance - AimDistance);
	Request.bEndsOnRamp = true;
	Request.RampEdgeDistance = FRounding::ToTenths(EdgeDistance);
	Request.RampTiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Tilt));
	Request.EndDrop = FRounding::ToTenths(Request.StartTopHeight() - EdgeTop);
	Request.LengthInPieces = FMath::RoundToInt(EdgeDistance / PieceLength + 0.5);
	return true;
}

bool FSmoothSlopeSession::IsRampOnALane(double RampAcross, const FVector &Right) const
{
	const double LaneWidth = Piece.GetSize().ClampedWidth();
	const double Reach = AimedRamp->RoomAlong(Right, LaneWidth) + AimedRampLimits::LaneTolerance;
	for (const double LaneOffset : FLaneLayout::Offsets(LaneCount(), LaneWidth))
	{
		if (FMath::Abs(RampAcross - LaneOffset) <= Reach)
		{
			return true;
		}
	}
	return false;
}

void FSmoothSlopeSession::AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const
{
	TPlacedStartSession::AddKeyPanelRows(OutRows);
	const bool bEndsOnRamp = Step == ESessionStep::ChoosingEnd && bHasPlannedRequest && PlannedRequest.bEndsOnRamp;
	OutRows.Add(bEndsOnRamp ? FKeyPanelRows::SlopeHeightFromRamp() : FKeyPanelRows::SlopeHeight(EndHeightSteps * FBuildLimits::EndHeightStep));
}

void FSmoothSlopeSession::ScrollWhileChoosingEnd(int32 Delta)
{
	EndHeightSteps = FBuildLimits::ClampEndHeightSteps(EndHeightSteps + (Delta > 0 ? -1 : 1));
}

FString FSmoothSlopeSession::DescribeBuild() const
{
	const FShapeSummary &Shape = Plan.Summary;
	const FString EndDescription = PlannedRequest.bEndsOnRamp
									   ? FString::Printf(TEXT("onto a %.2f deg ramp %.0f cm along"), PlannedRequest.RampTiltDegrees, PlannedRequest.RampEdgeDistance)
									   : FString::Printf(TEXT("length %d"), PlannedRequest.LengthInPieces);
	return FString::Printf(
		TEXT("Slope: built %d pieces of %s (%s, drop %.0f cm, %d wide; %d tilted: %d/%d/%d, largest step %.3f deg, steepest %.3f deg, spare %.0f cm)"),
		Plan.Pieces.Num(), *BuildClassName(), *EndDescription, PlannedRequest.EndDrop, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.HiddenSpare);
}
