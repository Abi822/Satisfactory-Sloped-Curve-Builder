#include "Geometry/Turn/SmoothTurnPlanner.h"

#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelFrame.h"
#include "Geometry/Turn/SmoothTurnSolver.h"

FBuildPlan FSmoothTurnPlanner::Plan(const FTurnRequest& Request)
{
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double PieceWidth = Request.PieceSize.ClampedWidth();
	const int32 AheadCount = FMath::Clamp(Request.AheadCount, 1, FBuildLimits::MaxTurnSizeInPieces);
	const int32 AsideCount = FMath::Clamp(Request.AsideCount, 1, FBuildLimits::MaxTurnSizeInPieces);
	const int32 TurnSize = FMath::Min(AheadCount, AsideCount);
	const int32 StraightsBefore = AheadCount - TurnSize;
	const int32 StraightsAfter = AsideCount - TurnSize;
	const double TurnSign = Request.TurnSign();
	const FVector Direction = Request.Direction();

	TArray<double, TInlineAllocator<4>> InwardOffsets;
	const FLaneLayout::FLaneOffsets LaneOffsets = FLaneLayout::Offsets(Request.LaneCount, PieceWidth);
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
	Gap.PieceLength = PieceLength;
	Gap.PieceWidth = PieceWidth;
	for (const double InwardOffset : InwardOffsets)
	{
		Gap.LaneDepths.Add(InwardOffset - OutermostOffset);
	}

	const FSmoothTurnSolver Solver(Gap);
	const TOptional<FTurnShape> Shape = Solver.FindLeastStretchedShape();
	if (!Shape)
	{
		return FBuildPlan::Failed(EBuildProblem::TurnTooTight);
	}

	const FQuat StartRotation = FRotator(0.0, Request.YawDegrees, 0.0).Quaternion();
	const FQuat EndRotation = FRotator(0.0, Request.YawDegrees + TurnSign * 90.0, 0.0).Quaternion();
	const FLevelFrame StartFrame = FLevelFrame::Turning(Request.StartPivot, Direction, TurnSign);
	const FLevelFrame TurnFrame = FLevelFrame::Turning(StartFrame.Locate(FVector2D(StraightsBefore * PieceLength, 0.0)), Direction, TurnSign);
	const int32 PlacedLaneIndex = FLaneLayout::PlacedLaneIndex(Request.LaneCount);

	FBuildPlan Plan;
	Plan.Summary.TiltedCount = Shape->PieceCount();
	Plan.Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestJointTurn());
	for (int32 Lane = 0; Lane < InwardOffsets.Num(); ++Lane)
	{
		const double InwardOffset = InwardOffsets[Lane];
		int32 IndexAlongLane = 0;
		for (int32 Straight = 0; Straight <= StraightsBefore; ++Straight)
		{
			const FVector Location = StartFrame.Locate(FVector2D(Straight * PieceLength, InwardOffset));
			Plan.Pieces.Add(FPlannedPiece{FTransform(StartRotation, Location), Lane == PlacedLaneIndex && Straight == 0, IndexAlongLane++ % 2 == 1});
		}
		for (const FTurnPiece& Piece : Solver.LayLane(*Shape, Gap.LaneDepths[Lane]))
		{
			const FTransform Transform = TurnFrame.Place(Piece.Centre, Piece.Heading, Piece.Length, PieceLength);
			Plan.Pieces.Add(FPlannedPiece{Transform, false, IndexAlongLane++ % 2 == 1});
			Plan.Summary.NoteScaleOf(Transform);
		}
		for (int32 Straight = 0; Straight <= StraightsAfter; ++Straight)
		{
			const FVector2D Centre(TurnSize * PieceLength - InwardOffset, (TurnSize + Straight) * PieceLength);
			Plan.Pieces.Add(FPlannedPiece{FTransform(EndRotation, TurnFrame.Locate(Centre)), false, IndexAlongLane++ % 2 == 1});
		}
	}
	return Plan;
}
