#include "Placement/SmoothTurnSession.h"

#include "Geometry/LevelDirections.h"
#include "Geometry/SlopeLimits.h"

FTurnRequest FSmoothTurnSession::RequestTowardsAim()
{
	FTurnRequest Request = RequestLeaving(Start.GetSideFacingAway());
	const double PieceLength = Piece.GetSize().ClampedLength();
	const FVector Direction = Request.Direction();
	const FVector LevelChord = LevelChordToAim();
	const double Ahead = FVector::DotProduct(LevelChord, Direction);
	const double Aside = FVector::DotProduct(LevelChord, FLevelDirections::RightOf(Direction));
	const int32 MaxCount = FSlopeLimits::MaxTurnSizeInFoundations;
	Request.bTurnsRight = Aside >= 0.0;
	Request.AheadCount = FMath::Clamp(FMath::RoundToInt(Ahead / PieceLength), 1, MaxCount);
	Request.AsideCount = FMath::Clamp(FMath::RoundToInt(FMath::Abs(Aside) / PieceLength), 1, MaxCount);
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
