#include "Sessions/SmoothTurnSession.h"

#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"

FTurnRequest FSmoothTurnSession::RequestTowardsAim()
{
	FTurnRequest Request = RequestLeaving(Start.GetSideFacingAway());
	const double PieceLength = Piece.GetSize().ClampedLength();
	const FVector Direction = Request.Direction();
	const FVector ToAim = LevelOffsetToAim();
	const double Ahead = FVector::DotProduct(ToAim, Direction);
	const double Aside = FVector::DotProduct(ToAim, FLevelDirections::RightOf(Direction));
	const int32 MaxCount = FBuildLimits::MaxTurnSizeInPieces;
	Request.bTurnsRight = Aside >= 0.0;
	Request.AheadCount = FMath::Clamp(FMath::RoundToInt(Ahead / PieceLength), 1, MaxCount);
	Request.AsideCount = FMath::Clamp(FMath::RoundToInt(FMath::Abs(Aside) / PieceLength), 1, MaxCount);
	return Request;
}

FString FSmoothTurnSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	return FString::Printf(
		TEXT("Smooth Turn: built %d pieces of %s (turns %s, end %d ahead and %d aside, %d wide; %d turned pieces a lane, largest joint %.2f deg, %.3f to %.3f long)"),
		Plan.Pieces.Num(), *BuildClassName(), PlannedRequest.bTurnsRight ? TEXT("right") : TEXT("left"),
		PlannedRequest.AheadCount, PlannedRequest.AsideCount, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.LargestStepDegrees, Shape.ShortestScale, Shape.LongestScale);
}
