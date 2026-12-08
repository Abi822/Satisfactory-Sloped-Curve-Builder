#include "Geometry/SmoothTurnSolver.h"

#include "Geometry/SideView.h"
#include "Geometry/SlopeLimits.h"

double FTurnShape::LargestJointTurn() const
{
	double Largest = 0.0;
	for (const double JointTurn : JointTurns)
	{
		Largest = FMath::Max(Largest, JointTurn);
	}
	return Largest;
}

double FTurnShape::HeadingBeforeJoint(int32 Joint) const
{
	return Joint == 0 ? 0.0 : Headings[Joint - 1];
}

double FTurnShape::HeadingAfterJoint(int32 Joint) const
{
	return Joint == Headings.Num() ? UE_DOUBLE_HALF_PI : Headings[Joint];
}

FTurnShape FSmoothTurnSolver::ShapeWith(int32 PieceCount) const
{
	const int32 JointCount = PieceCount + 1;
	const int32 EasingJoints = FMath::Max(1, FMath::RoundToInt(JointCount / 4.0));

	TArray<int32> JointWeights;
	int32 WeightSum = 0;
	for (int32 Joint = 0; Joint < JointCount; ++Joint)
	{
		const int32 Weight = FMath::Min3(Joint + 1, JointCount - Joint, EasingJoints);
		JointWeights.Add(Weight);
		WeightSum += Weight;
	}
	const double TurnPerWeight = UE_DOUBLE_HALF_PI / WeightSum;

	FTurnShape Shape;
	double Heading = 0.0;
	double ForwardPerLength = 0.0;
	for (int32 Joint = 0; Joint < JointCount; ++Joint)
	{
		const double JointTurn = JointWeights[Joint] * TurnPerWeight;
		Shape.JointTurns.Add(JointTurn);
		if (Joint < PieceCount)
		{
			Heading += JointTurn;
			Shape.Headings.Add(Heading);
			ForwardPerLength += FMath::Cos(Heading);
		}
	}

	const double OuterLength = Gap.OuterReach / ForwardPerLength;
	FVector2D Corner(0.5 * Gap.FoundationLength, Gap.OuterEdge);
	Shape.OuterCorners.Add(Corner);
	for (const double PieceHeading : Shape.Headings)
	{
		Corner += OuterLength * FSideDirection::Along(PieceHeading);
		Shape.OuterCorners.Add(Corner);
	}
	return Shape;
}

TArray<FTurnPiece> FSmoothTurnSolver::LayLane(const FTurnShape& Shape, double Depth) const
{
	TArray<FVector2D> LaneCorners;
	LaneCorners.Reserve(Shape.OuterCorners.Num());
	for (int32 Joint = 0; Joint < Shape.OuterCorners.Num(); ++Joint)
	{
		const double BisectingHeading = 0.5 * (Shape.HeadingBeforeJoint(Joint) + Shape.HeadingAfterJoint(Joint));
		const double Reach = Depth / FMath::Cos(0.5 * Shape.JointTurns[Joint]);
		LaneCorners.Add(Shape.OuterCorners[Joint] + Reach * FSideDirection::IntoPiece(BisectingHeading));
	}

	TArray<FTurnPiece> Pieces;
	Pieces.Reserve(Shape.PieceCount());
	for (int32 Index = 0; Index < Shape.PieceCount(); ++Index)
	{
		const FVector2D& From = LaneCorners[Index];
		const FVector2D& To = LaneCorners[Index + 1];
		FTurnPiece& Piece = Pieces.AddDefaulted_GetRef();
		Piece.Heading = Shape.Headings[Index];
		Piece.Length = FVector2D::DotProduct(To - From, FSideDirection::Along(Piece.Heading));
		Piece.Centre = 0.5 * (From + To) + (0.5 * Gap.FoundationLength) * FSideDirection::IntoPiece(Piece.Heading);
	}
	return Pieces;
}

bool FSmoothTurnSolver::StaysOnStartFoundation(const FTurnPiece& FirstPiece) const
{
	const FVector2D BackInnerCorner = FirstPiece.Centre
		- (0.5 * FirstPiece.Length) * FSideDirection::Along(FirstPiece.Heading)
		+ (0.5 * Gap.FoundationLength) * FSideDirection::IntoPiece(FirstPiece.Heading);
	return BackInnerCorner.X >= -0.5 * Gap.FoundationLength - 0.01;
}

TOptional<double> FSmoothTurnSolver::WorstStretchOf(const FTurnShape& Shape) const
{
	double WorstStretch = 0.0;
	for (const double Depth : Gap.LaneDepths)
	{
		const TArray<FTurnPiece> LanePieces = LayLane(Shape, Depth);
		if (LanePieces.IsEmpty() || !StaysOnStartFoundation(LanePieces[0]))
		{
			return {};
		}
		for (const FTurnPiece& Piece : LanePieces)
		{
			const double Scale = Piece.Length / Gap.FoundationLength;
			if (Scale < FSlopeLimits::TurnShortestScale || Scale > FSlopeLimits::TurnLongestScale)
			{
				return {};
			}
			WorstStretch = FMath::Max(WorstStretch, FMath::Abs(FMath::Loge(Scale)));
		}
	}
	return WorstStretch;
}

TOptional<FTurnShape> FSmoothTurnSolver::FindLeastStretchedShape() const
{
	if (Gap.OuterReach <= 0.0 || Gap.LaneDepths.IsEmpty())
	{
		return {};
	}

	const double LargestAllowedJoint = FMath::DegreesToRadians(FSlopeLimits::MaxTurnJointDegrees);
	TOptional<FTurnShape> Best;
	for (int32 PieceCount = 1; PieceCount <= FSlopeLimits::MaxTurnPieces; ++PieceCount)
	{
		FTurnShape Shape = ShapeWith(PieceCount);
		if (Shape.LargestJointTurn() > LargestAllowedJoint + 1.e-12)
		{
			continue;
		}
		const TOptional<double> WorstStretch = WorstStretchOf(Shape);
		if (!WorstStretch)
		{
			continue;
		}
		Shape.WorstStretch = *WorstStretch;
		if (!Best || Shape.WorstStretch < Best->WorstStretch - 1.e-9)
		{
			Best = MoveTemp(Shape);
		}
	}
	return Best;
}
