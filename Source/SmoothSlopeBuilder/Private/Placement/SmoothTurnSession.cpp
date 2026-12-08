#include "Placement/SmoothTurnSession.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FTurnRequest FSmoothTurnSession::RequestTowardsAim()
{
	const FTransform& StartTransform = Start.GetTransform();

	FTurnRequest Request;
	Request.StartPivot = StartTransform.GetLocation();
	Request.YawDegrees = StartTransform.Rotator().Yaw;
	Request.ExitSide = Start.GetSideFacingAway();
	Request.LaneCount = LaneCount();
	Request.Foundation = Foundation;

	const FVector Direction = Request.Direction();
	const FVector LevelChord(AimPoint.X - Request.StartPivot.X, AimPoint.Y - Request.StartPivot.Y, 0.0);
	const double Ahead = FVector::DotProduct(LevelChord, Direction);
	const double Aside = FVector::DotProduct(LevelChord, FLevelDirections::RightOf(Direction));
	const int32 MaxCount = FSlopeLimits::MaxTurnSizeInFoundations;
	Request.bTurnsRight = Aside >= 0.0;
	Request.AheadCount = FMath::Clamp(FMath::RoundToInt(Ahead / Foundation.Size), 1, MaxCount);
	Request.AsideCount = FMath::Clamp(FMath::RoundToInt(FMath::Abs(Aside) / Foundation.Size), 1, MaxCount);
	return Request;
}

FString FSmoothTurnSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	return FString::Printf(
		TEXT("Smooth Turn: built %d foundations of %s (turns %s, end %d ahead and %d aside, %d wide; %d turned pieces a lane, largest joint %.2f deg, %.3f to %.3f long)"),
		Plan.Foundations.Num(), *BuildClassName(), PlannedRequest.bTurnsRight ? TEXT("right") : TEXT("left"),
		PlannedRequest.AheadCount, PlannedRequest.AsideCount, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
