#include "Placement/SmoothSlopeSession.h"

#include "Config/BuilderConfig.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/Rounding.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/AimedFoundation.h"
#include "Placement/HeightSettingRow.h"
#include "Placement/HologramAccess.h"

FSlopeRequest FSmoothSlopeSession::RequestTowardsAim()
{
	RememberAimedRamp();
	FSlopeRequest Request = RequestLeaving(ExitSideTowardAim());
	Request.MaxTiltDegrees = FBuilderConfig::MaxSlopeTiltDegrees();
	const double AimDistance = FVector::DotProduct(Request.Direction(), LevelChordToAim());
	const FPieceSize& Size = Piece.GetSize();

	FSlopeRequest OntoRamp = Request;
	if (TryEndOnAimedRamp(OntoRamp) && OntoRamp.IsWithinLimits())
	{
		return OntoRamp;
	}

	const AFGBuildableHologram* Owner = GetHologram();
	if (Owner && FHologramAccess::IsSnapKeyHeld(*Owner))
	{
		const double StartTop = Request.StartPivot.Z + 0.5 * Size.ClampedThickness();
		const int32 AimedSteps = FMath::RoundToInt((StartTop - AimPoint.Z) / FSlopeLimits::EndHeightStep);
		EndHeightSteps = FMath::Clamp(AimedSteps, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
	}
	const int32 ShortestLength = EndHeightSteps != 0 ? FSlopeLimits::MinTiltedLengthInFoundations : 1;
	const int32 AimedLength = FMath::RoundToInt(AimDistance / Size.ClampedLength());
	Request.LengthInFoundations = FMath::Clamp(AimedLength, ShortestLength, FSlopeLimits::MaxLengthInFoundations);
	Request.EndDrop = EndHeightSteps * FSlopeLimits::EndHeightStep;
	return Request;
}

void FSmoothSlopeSession::RememberAimedRamp()
{
	if (IsHeldInPlace())
	{
		return;
	}
	const AFGBuildableHologram* Owner = GetHologram();
	AimedRamp = FAimedFoundation::FromHit(Owner ? Owner->GetWorld() : nullptr, LastHit);
}

bool FSmoothSlopeSession::TryEndOnAimedRamp(FSlopeRequest& Request) const
{
	if (!LastHit.bBlockingHit || LastHit.ImpactNormal.Z < 0.5)
	{
		return false;
	}
	const TOptional<FAimedFoundation>& Ramp = AimedRamp;
	if (!Ramp || !Ramp->IsRamp())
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

	const FVector& StartPivot = Request.StartPivot;
	const FPieceSize& Size = Piece.GetSize();
	const FVector ToRamp = Ramp->GetLocation() - StartPivot;
	const double RampAcross = FVector::DotProduct(ToRamp, Right);
	const double LaneReach = FMath::Max(0.5 * (Ramp->SizeAlong(Right) - Size.ClampedWidth()), 0.0) + 50.0;
	const bool bRampIsOnALane = FSlopeLanes::Offsets(LaneCount(), Size.ClampedWidth()).ContainsByPredicate(
		[RampAcross, LaneReach](double LaneOffset) { return FMath::Abs(RampAcross - LaneOffset) <= LaneReach; });
	if (!bRampIsOnALane)
	{
		return false;
	}

	const double Tilt = Ramp->RampTopTilt(Direction);
	if (FMath::Abs(Tilt) < FMath::DegreesToRadians(1.0))
	{
		return false;
	}
	const double EdgeDistance = FVector::DotProduct(ToRamp, Direction) - 0.5 * Ramp->SizeAlong(Direction);
	if (EdgeDistance < 1.5 * Size.ClampedLength() - 1.0)
	{
		return false;
	}

	const double AimDistance = FVector::DotProduct(AimPoint - StartPivot, Direction);
	const double EdgeTop = AimPoint.Z - FMath::Tan(Tilt) * (EdgeDistance - AimDistance);
	Request.bEndsOnRamp = true;
	Request.RampEdgeDistance = FRounding::ToTenths(EdgeDistance);
	Request.RampTiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Tilt));
	Request.EndDrop = FRounding::ToTenths(StartPivot.Z + 0.5 * Size.ClampedThickness() - EdgeTop);
	Request.LengthInFoundations = FMath::RoundToInt(EdgeDistance / Size.ClampedLength() + 0.5);
	return true;
}

void FSmoothSlopeSession::AddSettingRows(TArray<FSettingRow>& OutRows) const
{
	TPlacedStartSession::AddSettingRows(OutRows);
	if (Step == ESessionStep::ChoosingEnd && bHasPlannedRequest && PlannedRequest.bEndsOnRamp)
	{
		OutRows.Add(FSettingRow{
			NSLOCTEXT("SmoothSlopeBuilder", "Setting.HeightFromRamp", "Height: from the ramp"),
			NSLOCTEXT("SmoothSlopeBuilder", "Setting.RampKeys", "Aim at a ramp")});
		return;
	}
	OutRows.Add(FHeightSettingRow::Make(EndHeightSteps * FSlopeLimits::EndHeightStep,
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.SlopeHeightKeys", "Scroll / Hold {0}"), EKeys::LeftControl.GetDisplayName())));
}

void FSmoothSlopeSession::ScrollWhileChoosingEnd(int32 Delta)
{
	const int32 StepChange = Delta > 0 ? -1 : 1;
	EndHeightSteps = FMath::Clamp(EndHeightSteps + StepChange, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
}

FString FSmoothSlopeSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	const FString EndDescription = PlannedRequest.bEndsOnRamp
		? FString::Printf(TEXT("onto a %.2f deg ramp %.0f cm along"), PlannedRequest.RampTiltDegrees, PlannedRequest.RampEdgeDistance)
		: FString::Printf(TEXT("length %d"), PlannedRequest.LengthInFoundations);
	return FString::Printf(
		TEXT("Smooth Slope: built %d foundations of %s (%s, drop %.0f cm, %d wide; %d tilted: %d/%d/%d, largest step %.3f deg, steepest %.3f deg, spare %.0f cm)"),
		Plan.Foundations.Num(), *BuildClassName(), *EndDescription, PlannedRequest.EndDrop, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.HiddenSpare);
}
