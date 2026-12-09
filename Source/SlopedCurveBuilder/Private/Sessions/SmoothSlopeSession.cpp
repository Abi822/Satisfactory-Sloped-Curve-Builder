#include "Sessions/SmoothSlopeSession.h"
#include "Config/BuilderConfig.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/Rounding.h"
#include "Hologram/FGBuildableHologram.h"
#include "Hooks/HologramAccess.h"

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
	const int32 ShortestLength = EndHeightSteps != 0 ? FBuildLimits::MinTiltedLengthInPieces : 1;
	const int32 AimedLength = FMath::RoundToInt(AimDistance / Piece.GetSize().ClampedLength());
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
	if (!LastHit.bBlockingHit || LastHit.ImpactNormal.Z < 0.5 || !AimedRamp || !AimedRamp->IsRamp())
	{
		return false;
	}

	const FVector Direction = Request.Direction();
	const FVector Right = FLevelDirections::RightOf(Direction);
	const FVector Normal = FVector(LastHit.ImpactNormal).GetSafeNormal();
	if (FMath::Abs(FVector::DotProduct(Normal, Right)) > 0.01)
	{
		return false;
	}

	const FVector &StartPivot = Request.StartPivot;
	const FPieceSize &Size = Piece.GetSize();
	const FVector ToRamp = AimedRamp->GetLocation() - StartPivot;
	const double RampAcross = FVector::DotProduct(ToRamp, Right);
	const double LaneReach = FMath::Max(0.5 * (AimedRamp->SizeAlong(Right) - Size.ClampedWidth()), 0.0) + 50.0;
	const bool bRampIsOnALane = FLaneLayout::Offsets(LaneCount(), Size.ClampedWidth()).ContainsByPredicate([RampAcross, LaneReach](double LaneOffset)
																										   { return FMath::Abs(RampAcross - LaneOffset) <= LaneReach; });
	if (!bRampIsOnALane)
	{
		return false;
	}

	const double Tilt = AimedRamp->RampTopTilt(Direction);
	if (FMath::Abs(Tilt) < FMath::DegreesToRadians(1.0))
	{
		return false;
	}
	const double EdgeDistance = FVector::DotProduct(ToRamp, Direction) - 0.5 * AimedRamp->SizeAlong(Direction);
	if (EdgeDistance < 1.5 * Size.ClampedLength() - 1.0)
	{
		return false;
	}

	const double AimDistance = FVector::DotProduct(AimPoint - StartPivot, Direction);
	const double EdgeTop = AimPoint.Z - FMath::Tan(Tilt) * (EdgeDistance - AimDistance);
	Request.bEndsOnRamp = true;
	Request.RampEdgeDistance = FRounding::ToTenths(EdgeDistance);
	Request.RampTiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Tilt));
	Request.EndDrop = FRounding::ToTenths(Request.StartTopHeight() - EdgeTop);
	Request.LengthInPieces = FMath::RoundToInt(EdgeDistance / Size.ClampedLength() + 0.5);
	return true;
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
