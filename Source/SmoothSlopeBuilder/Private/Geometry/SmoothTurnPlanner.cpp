#include "Geometry/SmoothTurnPlanner.h"

#include "Geometry/LevelFrame.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Geometry/SmoothTurnSolver.h"

FSlopePlan FSmoothTurnPlanner::Plan(const FTurnRequest& Request)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceWidth = Request.PieceSize.ClampedWidth();
	const int32 AheadCount = FMath::Clamp(Request.AheadCount, 1, FSlopeLimits::MaxTurnSizeInFoundations);
	const int32 AsideCount = FMath::Clamp(Request.AsideCount, 1, FSlopeLimits::MaxTurnSizeInFoundations);
	const int32 TurnSize = FMath::Min(AheadCount, AsideCount);
	const int32 StraightsBefore = AheadCount - TurnSize;
	const int32 StraightsAfter = AsideCount - TurnSize;
	const double TurnSign = Request.TurnSign();
	const FVector Direction = Request.Direction();

	TArray<double, TInlineAllocator<4>> InwardOffsets;
	const FSlopeLanes::FLaneOffsets LaneOffsets = FSlopeLanes::Offsets(Request.LaneCount, PieceWidth);
	for (const double LaneOffset : LaneOffsets)
	{
		InwardOffsets.Add(TurnSign * LaneOffset);
	}
	double OutermostOffset = InwardOffsets[0];
	for (const double InwardOffset : InwardOffsets)
	{
		OutermostOffset = FMath::Min(OutermostOffset, InwardOffset);
	}

	FTurnGap Gap;
	Gap.OuterReach = TurnSize * PieceLength - OutermostOffset + 0.5 * (PieceWidth - PieceLength);
	Gap.OuterEdge = OutermostOffset - 0.5 * PieceWidth;
	Gap.FoundationLength = PieceLength;
	Gap.FoundationWidth = PieceWidth;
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
	const FQuat EndRotation = FRotator(0.0, Request.YawDegrees + TurnSign * 90.0, 0.0).Quaternion();
	const FLevelFrame StartFrame = FLevelFrame::Turning(Request.StartPivot, Direction, TurnSign);
	const FLevelFrame TurnFrame = FLevelFrame::Turning(StartFrame.Locate(FVector2D(StraightsBefore * PieceLength, 0.0)), Direction, TurnSign);
	const int32 PlacedLaneIndex = FSlopeLanes::PlacedLaneIndex(Request.LaneCount);

	FSlopePlan Plan;
	FShapeSummary& Summary = Plan.Summary;
	Summary.ShortestScale = TNumericLimits<double>::Max();
	Summary.LongestScale = 0.0;
	for (int32 Lane = 0; Lane < InwardOffsets.Num(); ++Lane)
	{
		const double InwardOffset = InwardOffsets[Lane];
		int32 IndexAlongLane = 0;
		for (int32 Straight = 0; Straight <= StraightsBefore; ++Straight)
		{
			const FVector Location = StartFrame.Locate(FVector2D(Straight * PieceLength, InwardOffset));
			Plan.Foundations.Add(FPlannedFoundation{FTransform(StartRotation, Location), Lane == PlacedLaneIndex && Straight == 0, IndexAlongLane++ % 2 == 1});
		}
		for (const FTurnPiece& Piece : Solver.LayLane(*Shape, Gap.LaneDepths[Lane]))
		{
			const FTransform Transform = TurnFrame.Place(Piece.Centre, Piece.Heading, Piece.Length, PieceLength);
			Plan.Foundations.Add(FPlannedFoundation{Transform, false, IndexAlongLane++ % 2 == 1});
			Summary.ShortestScale = FMath::Min(Summary.ShortestScale, Transform.GetScale3D().X);
			Summary.LongestScale = FMath::Max(Summary.LongestScale, Transform.GetScale3D().X);
		}
		for (int32 Straight = 0; Straight <= StraightsAfter; ++Straight)
		{
			const FVector2D Centre(TurnSize * PieceLength - InwardOffset, (TurnSize + Straight) * PieceLength);
			Plan.Foundations.Add(FPlannedFoundation{FTransform(EndRotation, TurnFrame.Locate(Centre)), false, IndexAlongLane++ % 2 == 1});
		}
	}

	Summary.TiltedCount = Shape->PieceCount();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestJointTurn());
	Summary.PeakTiltDegrees = 90.0;
	return Plan;
}
