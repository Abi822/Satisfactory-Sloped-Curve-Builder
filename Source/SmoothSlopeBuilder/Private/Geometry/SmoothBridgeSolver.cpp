#include "Geometry/SmoothBridgeSolver.h"

#include "Geometry/SlopeLimits.h"

FVector2D FSmoothBridgeSolver::ReachPerLength(const FTiltShape& Shape) const
{
	const FVector2D EaseInReach = FSideDirection::SumAlongSteps(Gap.StartTilt, Shape.EaseInStep(Gap), Shape.EaseInSteps - 1);
	const FVector2D EaseOutReach = FSideDirection::SumAlongSteps(Shape.PeakTilt, Shape.EaseOutStep(Gap), Shape.EaseOutSteps() - 1);
	return EaseInReach + Shape.MiddleCount * FSideDirection::Along(Shape.PeakTilt) + EaseOutReach;
}

TOptional<FBridgeShape> FSmoothBridgeSolver::SolvePeakTilt(int32 PieceCount, int32 MiddleCount, int32 EaseInSteps) const
{
	FBridgeShape Shape;
	Shape.PieceCount = PieceCount;
	Shape.MiddleCount = MiddleCount;
	Shape.EaseInSteps = EaseInSteps;

	const double TargetAngle = FMath::Atan2(Gap.Drop, Gap.Span);
	const auto AimErrorAt = [this, &Shape, TargetAngle](double Peak)
	{
		Shape.PeakTilt = Peak;
		const FVector2D Reach = ReachPerLength(Shape);
		return FMath::Atan2(Reach.Y, Reach.X) - TargetAngle;
	};

	double Low = -FMath::DegreesToRadians(FSlopeLimits::BridgeMaxTiltDegrees);
	double High = FMath::DegreesToRadians(FSlopeLimits::BridgeMaxTiltDegrees);
	if (AimErrorAt(Low) > 0.0 || AimErrorAt(High) < 0.0)
	{
		return {};
	}
	for (int32 Iteration = 0; Iteration < 60; ++Iteration)
	{
		const double Middle = 0.5 * (Low + High);
		(AimErrorAt(Middle) > 0.0 ? High : Low) = Middle;
	}

	Shape.PeakTilt = 0.5 * (Low + High);
	const FVector2D Reach = ReachPerLength(Shape);
	if (Reach.X < 1.e-9 || Gap.Span / Reach.X < 1.0)
	{
		return {};
	}

	const double EaseInStep = Shape.EaseInStep(Gap);
	const double EaseOutStep = Shape.EaseOutStep(Gap);
	const double FirstTilt = Gap.StartTilt + EaseInStep;
	const double LastTilt = Gap.EndTilt - EaseOutStep;
	Shape.PieceLength = Gap.Span / Reach.X;
	Shape.LargestStep = FMath::Max(FMath::Abs(EaseInStep), FMath::Abs(EaseOutStep));
	Shape.bEndsTuckUnder = (Gap.OpeningAtStart(FirstTilt) <= 1.e-12 || Gap.CanTuckUnderStart(FirstTilt))
		&& (Gap.OpeningAtEnd(LastTilt) <= 1.e-12 || Gap.CanTuckUnderEnd(LastTilt));
	return Shape;
}

TOptional<FBridgeShape> FSmoothBridgeSolver::FindGentlestShape() const
{
	const double PathLength = FMath::Sqrt(Gap.Span * Gap.Span + Gap.Drop * Gap.Drop);
	const int32 FewestPieces = FMath::Max(FMath::RoundToInt(PathLength / Gap.FoundationLength), 1);
	const int32 ShortestPiecesFit = FMath::FloorToInt(PathLength / (FSlopeLimits::BridgeShortestScale * Gap.FoundationLength));
	const int32 MostPieces = FMath::Min(FMath::Max(FewestPieces, ShortestPiecesFit), FewestPieces + 8);
	const double TargetStep = FMath::DegreesToRadians(FSlopeLimits::BridgeTargetStepDegrees);

	TOptional<FBridgeShape> Best;
	for (int32 PieceCount = FewestPieces; PieceCount <= MostPieces; ++PieceCount)
	{
		TOptional<FBridgeShape> BestOfCount;
		for (int32 MiddleCount = 1; MiddleCount <= PieceCount; ++MiddleCount)
		{
			for (int32 EaseInSteps = 1; EaseInSteps <= PieceCount - MiddleCount + 1; ++EaseInSteps)
			{
				const TOptional<FBridgeShape> Shape = SolvePeakTilt(PieceCount, MiddleCount, EaseInSteps);
				if (Shape && (!BestOfCount || Shape->IsBetterThan(*BestOfCount)))
				{
					BestOfCount = Shape;
				}
			}
		}
		if (!BestOfCount)
		{
			continue;
		}
		if (!Best || BestOfCount->IsBetterThan(*Best))
		{
			Best = BestOfCount;
		}
		if (BestOfCount->bEndsTuckUnder && BestOfCount->LargestStep <= TargetStep + 1.e-9)
		{
			return Best;
		}
	}
	return Best;
}

FSideProfile FSmoothBridgeSolver::ProfileOf(const FBridgeShape& Shape) const
{
	return FSideProfile::StretchedFoundations(Shape.PieceTilts(Gap, 0.0), Gap, Shape.PieceLength);
}
