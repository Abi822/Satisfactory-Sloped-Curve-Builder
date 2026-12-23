#include "Geometry/Turn/SmoothTurnPlanner.h"
#include "Algo/MinElement.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LaneLayout.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/LevelFrame.h"
#include "Geometry/Turn/SmoothTurnSolver.h"

FBuildPlan FSmoothTurnPlanner::Plan(const FTurnRequest &Request)
{
	const int32 AheadCount = FMath::Clamp(Request.AheadCount, 1, FBuildLimits::MaxTurnSizeInPieces);
	const int32 AsideCount = FMath::Clamp(Request.AsideCount, 1, FBuildLimits::MaxTurnSizeInPieces);
	const int32 TurnSize = FMath::Min(AheadCount, AsideCount);
	const double PieceLength = Request.PieceSize.ClampedLength();
	const double TurnSign = Request.TurnSign();

	FLaneLayout::FLaneOffsets InwardOffsets = FLaneLayout::Offsets(Request.LaneCount, Request.PieceSize.ClampedWidth());
	for (double &Offset : InwardOffsets)
	{
		Offset *= TurnSign;
	}
	const FTurnGap Gap = GapFor(Request, TurnSize, InwardOffsets);
	const FSmoothTurnSolver Solver(Gap);
	const TOptional<FTurnShape> Shape = Solver.FindLeastStretchedShape();
	if (!Shape)
	{
		return FBuildPlan::Failed(EBuildProblem::TurnTooTight);
	}

	const int32 StraightsBefore = AheadCount - TurnSize;
	const int32 StraightsAfter = AsideCount - TurnSize;
	const FVector Direction = Request.Direction();
	const FQuat StartRotation = FLevelDirections::Heading(Request.YawDegrees);
	const FQuat EndRotation = FLevelDirections::Heading(Request.YawDegrees + TurnSign * 90.0);
	const FLevelFrame StartFrame = FLevelFrame::Turning(Request.StartPivot, Direction, TurnSign);
	const FLevelFrame TurnFrame = FLevelFrame::Turning(StartFrame.Locate(FVector2D(StraightsBefore * PieceLength, 0.0)), Direction, TurnSign);

	FBuildPlan Plan;
	Plan.Summary.TiltedCount = Shape->PieceCount();
	Plan.Summary.LargestStepDegrees = FMath::RadiansToDegrees(Shape->LargestJointTurn());
	for (int32 LaneIndex = 0; LaneIndex < InwardOffsets.Num(); ++LaneIndex)
	{
		const double InwardOffset = InwardOffsets[LaneIndex];
		TArray<FTransform> Lane;
		for (int32 Straight = 0; Straight <= StraightsBefore; ++Straight)
		{
			Lane.Add(FTransform(StartRotation, StartFrame.Locate(FVector2D(Straight * PieceLength, InwardOffset))));
		}
		for (const FTurnPiece &Piece : Solver.LayLane(*Shape, Gap.LaneDepths[LaneIndex]))
		{
			Lane.Add(TurnFrame.Place(Piece.Centre, Piece.Heading, Piece.Length, PieceLength));
		}
		for (int32 Straight = 0; Straight <= StraightsAfter; ++Straight)
		{
			const FVector2D Centre(TurnSize * PieceLength - InwardOffset, (TurnSize + Straight) * PieceLength);
			Lane.Add(FTransform(EndRotation, TurnFrame.Locate(Centre)));
		}
		Plan.AddLane(Lane);
	}
	return Plan;
}

FTurnGap FSmoothTurnPlanner::GapFor(const FTurnRequest &Request, int32 TurnSize, TConstArrayView<double> InwardOffsets)
{
	const double OutermostOffset = *Algo::MinElement(InwardOffsets);
	FTurnGap Gap;
	Gap.PieceLength = Request.PieceSize.ClampedLength();
	Gap.PieceWidth = Request.PieceSize.ClampedWidth();
	Gap.OuterReach = TurnSize * Gap.PieceLength - OutermostOffset + 0.5 * (Gap.PieceWidth - Gap.PieceLength);
	Gap.OuterEdge = OutermostOffset - 0.5 * Gap.PieceWidth;
	for (const double InwardOffset : InwardOffsets)
	{
		Gap.LaneDepths.Add(InwardOffset - OutermostOffset);
	}
	return Gap;
}
