#include "Geometry/SmoothTurnPlanner.h"

#include "Geometry/LevelFrame.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothTurnSolver.h"

FSlopePlan FSmoothTurnPlanner::Plan(const FTurnRequest& Request)
{
	const double FoundationLength = Request.Foundation.ClampedSize();
	const int32 AheadCount = FMath::Clamp(Request.AheadCount, 1, FSlopeLimits::MaxTurnSizeInFoundations);
	const int32 AsideCount = FMath::Clamp(Request.AsideCount, 1, FSlopeLimits::MaxTurnSizeInFoundations);
	const int32 TurnSize = FMath::Min(AheadCount, AsideCount);
	const int32 StraightsBefore = AheadCount - TurnSize;
	const int32 StraightsAfter = AsideCount - TurnSize;
	const double TurnSign = Request.TurnSign();
	const FVector Direction = Request.Direction();

	TArray<double, TInlineAllocator<4>> InwardOffsets;
	for (const double LaneOffset : FSlopeLanes::Offsets(Request.LaneCount, FoundationLength))
	{
		InwardOffsets.Add(TurnSign * LaneOffset);
	}
	double OutermostOffset = InwardOffsets[0];
	for (const double InwardOffset : InwardOffsets)
	{
		OutermostOffset = FMath::Min(OutermostOffset, InwardOffset);
	}

	FTurnGap Gap;
	Gap.OuterReach = TurnSize * FoundationLength - OutermostOffset;
	Gap.OuterEdge = OutermostOffset - 0.5 * FoundationLength;
	Gap.FoundationLength = FoundationLength;
	for (const double InwardOffset : InwardOffsets)
	{
		Gap.LaneDepths.Add(InwardOffset - OutermostOffset);
	}

	const FSmoothTurnSolver Solver(Gap);
	const TOptional<FTurnShape> Shape = Solver.FindLeastStretchedShape();
	if (!Shape)
	{
		return FSlopePlan::Failed(ESlopeProblem::TurnTooTight);
	}

	const FQuat StartRotation = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();
	const FLevelFrame StartFrame = FLevelFrame::Turning(Request.StartPivot, Direction, TurnSign);
	const FLevelFrame TurnFrame = FLevelFrame::Turning(StartFrame.Locate(FVector2D(StraightsBefore * FoundationLength, 0.0)), Direction, TurnSign);
	const int32 PlacedLaneIndex = FSlopeLanes::PlacedLaneIndex(Request.LaneCount);

	FSlopePlan Plan;
	FShapeSummary& Summary = Plan.Summary;
	Summary.ShortestScale = TNumericLimits<double>::Max();
	Summary.LongestScale = 0.0;
	for (int32 Lane = 0; Lane < InwardOffsets.Num(); ++Lane)
	{
		const double InwardOffset = InwardOffsets[Lane];
		for (int32 Straight = 0; Straight <= StraightsBefore; ++Straight)
		{
			const FVector Location = StartFrame.Locate(FVector2D(Straight * FoundationLength, InwardOffset));
			Plan.Foundations.Add(FPlannedFoundation{FTransform(StartRotation, Location), Lane == PlacedLaneIndex && Straight == 0});
		}
		for (const FTurnPiece& Piece : Solver.LayLane(*Shape, Gap.LaneDepths[Lane]))
		{
			const FTransform Transform = TurnFrame.Place(Piece.Centre, Piece.Heading, Piece.Length, FoundationLength);
			Plan.Foundations.Add(FPlannedFoundation{Transform, false});
			Summary.ShortestScale = FMath::Min(Summary.ShortestScale, Transform.GetScale3D().X);
			Summary.LongestScale = FMath::Max(Summary.LongestScale, Transform.GetScale3D().X);
		}
		for (int32 Straight = 0; Straight <= StraightsAfter; ++Straight)
		{
			const FVector2D Centre(TurnSize * FoundationLength - InwardOffset, (TurnSize + Straight) * FoundationLength);
			Plan.Foundations.Add(FPlannedFoundation{FTransform(StartRotation, TurnFrame.Locate(Centre)), false});
		}
	}

	Summary.TiltedCount = Shape->PieceCount();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestJointTurn());
	Summary.PeakTiltDegrees = 90.0;
	return Plan;
}
