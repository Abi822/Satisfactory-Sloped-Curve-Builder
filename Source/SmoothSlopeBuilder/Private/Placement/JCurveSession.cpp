#include "Placement/JCurveSession.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"
#include "Placement/HeightSettingRow.h"

FJCurveRequest FJCurveSession::RequestTowardsAim()
{
	const FTransform& StartTransform = Start.GetTransform();
	const FVector StartPivot = StartTransform.GetLocation();
	const double StartYaw = StartTransform.Rotator().Yaw;
	const FVector LevelChord(AimPoint.X - StartPivot.X, AimPoint.Y - StartPivot.Y, 0.0);
	const FLevelDirections::FFourDirections Sides = FLevelDirections::GridAround(StartYaw);
	const int32 ExitSide = FLevelDirections::IndexOfMostAligned(Sides, LevelChord);
	const double AimAlong = FVector::DotProduct(Sides[ExitSide], LevelChord);
	const int32 BendCount = FBuilderSettings::Local().GetBendSize();

	FJCurveRequest Request;
	Request.StartPivot = StartPivot;
	Request.YawDegrees = StartYaw;
	Request.ExitSide = ExitSide;
	Request.LaneCount = LaneCount();
	Request.Foundation = Foundation;
	Request.BendInFoundations = BendCount;
	const int32 AimedReach = FMath::RoundToInt((AimAlong - 0.5 * Foundation.Size) / Foundation.Size);
	Request.ReachInFoundations = FMath::Clamp(AimedReach, BendCount, FSlopeLimits::MaxLengthInFoundations);

	const double StartTop = StartPivot.Z + 0.5 * Foundation.Height;
	const int32 AimedSteps = FMath::RoundToInt((StartTop - AimPoint.Z) / FSlopeLimits::EndHeightStep) + HeightNudgeSteps;
	const int32 EndSteps = FMath::Clamp(AimedSteps, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
	Request.EndDrop = EndSteps * FSlopeLimits::EndHeightStep;
	return Request;
}

bool FJCurveSession::TryChooseStart()
{
	if (!TPlacedStartSession::TryChooseStart())
	{
		return false;
	}
	HeightNudgeSteps = 0;
	return true;
}

void FJCurveSession::ScrollWhileChoosingEnd(int32 Delta)
{
	HeightNudgeSteps += Delta > 0 ? -1 : 1;
}

void FJCurveSession::AddSettingRows(TArray<FSettingRow>& OutRows) const
{
	TPlacedStartSession::AddSettingRows(OutRows);
	OutRows.Add(FSettingRow{
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Bend", "Bend: {0} {0}|plural(one=foundation,other=foundations)"), FBuilderSettings::Local().GetBendSize()),
		FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.BendKeys", "{0} + Scroll"), FSettingKeys::BendKey.GetDisplayName())});
	if (Step == ESessionStep::ChoosingEnd && bHasPlannedRequest)
	{
		OutRows.Add(FHeightSettingRow::Make(PlannedRequest.EndDrop,
			NSLOCTEXT("SmoothSlopeBuilder", "Setting.JCurveHeightKeys", "Aim / Scroll")));
	}
}

FString FJCurveSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	return FString::Printf(
		TEXT("J Curve: built %d foundations of %s (%s %.0f cm, reach %d, bend %d, %d wide; %d bend pieces, largest step %.2f deg, %.3f to %.3f long)"),
		Plan.Foundations.Num(), *BuildClassName(), PlannedRequest.Climbs() ? TEXT("up") : TEXT("down"),
		FMath::Abs(PlannedRequest.EndDrop), PlannedRequest.ReachInFoundations, PlannedRequest.BendInFoundations, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
