#include "Geometry/Common/StretchedPieceSolver.h"
#include "Geometry/Common/BuildLimits.h"

namespace StretchedPieceLimits
{
	constexpr int32 PeakTiltHalvings = 60;
	constexpr int32 MostExtraPieces = 8;
	constexpr double ShortestReach = 1.e-9;
	constexpr double SmallestOpening = 1.e-12;
}

FVector2D FStretchedPieceSolver::ReachPerLength(const FTiltShape &Shape) const
{
	const FVector2D EaseInReach = FSideDirection::SumAlongSteps(Gap.StartTilt, Shape.EaseInStep(Gap), Shape.EaseInSteps - 1);
	const FVector2D EaseOutReach = FSideDirection::SumAlongSteps(Shape.PeakTilt, Shape.EaseOutStep(Gap), Shape.EaseOutSteps() - 1);
	return EaseInReach + Shape.MiddleCount * FSideDirection::Along(Shape.PeakTilt) + EaseOutReach;
}

TOptional<FStretchedShape> FStretchedPieceSolver::SolvePeakTilt(int32 PieceCount, int32 MiddleCount, int32 EaseInSteps) const
{
	FStretchedShape Shape;
	Shape.PieceCount = PieceCount;
	Shape.MiddleCount = MiddleCount;
	Shape.EaseInSteps = EaseInSteps;

	const double TargetTilt = Gap.StraightTilt();
	const auto AimErrorAt = [this, &Shape, TargetTilt](double Peak)
	{
		Shape.PeakTilt = Peak;
		const FVector2D Reach = ReachPerLength(Shape);
		return FMath::Atan2(Reach.Y, Reach.X) - TargetTilt;
	};

	double Low = Gap.LowestPeakTilt;
	double High = Gap.HighestPeakTilt;
	if (AimErrorAt(Low) > 0.0 || AimErrorAt(High) < 0.0)
	{
		return {};
	}
	for (int32 Halving = 0; Halving < StretchedPieceLimits::PeakTiltHalvings; ++Halving)
	{
		const double Middle = 0.5 * (Low + High);
		if (AimErrorAt(Middle) > 0.0)
		{
			High = Middle;
		}
		else
		{
			Low = Middle;
		}
	}

	Shape.PeakTilt = 0.5 * (Low + High);
	const FVector2D Reach = ReachPerLength(Shape);
	if (Reach.X < StretchedPieceLimits::ShortestReach || Gap.Span / Reach.X < 1.0)
	{
		return {};
	}

	const double EaseInStep = Shape.EaseInStep(Gap);
	const double EaseOutStep = Shape.EaseOutStep(Gap);
	Shape.StretchedLength = Gap.Span / Reach.X;
	Shape.LargestStep = FMath::Max(FMath::Abs(EaseInStep), FMath::Abs(EaseOutStep));
	Shape.bEndsTuckUnder = EndsTuckUnder(Gap.StartTilt + EaseInStep, Gap.EndTilt - EaseOutStep);
	return Shape;
}

bool FStretchedPieceSolver::EndsTuckUnder(double FirstTilt, double LastTilt) const
{
	const bool bStartIsClosed = Gap.OpeningAtStart(FirstTilt) <= StretchedPieceLimits::SmallestOpening;
	const bool bEndIsClosed = Gap.OpeningAtEnd(LastTilt) <= StretchedPieceLimits::SmallestOpening;
	return (bStartIsClosed || Gap.CanTuckUnderStart(FirstTilt)) && (bEndIsClosed || Gap.CanTuckUnderEnd(LastTilt));
}

TOptional<FStretchedShape> FStretchedPieceSolver::GentlestShapeOf(int32 PieceCount) const
{
	TOptional<FStretchedShape> Gentlest;
	for (int32 MiddleCount = 1; MiddleCount <= PieceCount; ++MiddleCount)
	{
		for (int32 EaseInSteps = 1; EaseInSteps <= PieceCount - MiddleCount + 1; ++EaseInSteps)
		{
			const TOptional<FStretchedShape> Shape = SolvePeakTilt(PieceCount, MiddleCount, EaseInSteps);
			if (Shape && Shape->StartsGentlyEnough(Gap) && (!Gentlest || Shape->IsBetterThan(*Gentlest)))
			{
				Gentlest = Shape;
			}
		}
	}
	return Gentlest;
}

TOptional<FStretchedShape> FStretchedPieceSolver::FindGentlestShape() const
{
	const double PathLength = Gap.StraightDistance();
	const int32 FewestPieces = FMath::Max(FMath::RoundToInt(PathLength / Gap.PieceLength), 1);
	const int32 ShortestPiecesFit = FMath::FloorToInt(PathLength / (FBuildLimits::BridgeShortestScale * Gap.PieceLength));
	const int32 MostPieces = FMath::Clamp(ShortestPiecesFit, FewestPieces, FewestPieces + StretchedPieceLimits::MostExtraPieces);
	const double TargetStep = FMath::DegreesToRadians(FBuildLimits::BridgeTargetStepDegrees);

	TOptional<FStretchedShape> Best;
	for (int32 PieceCount = FewestPieces; PieceCount <= MostPieces; ++PieceCount)
	{
		const TOptional<FStretchedShape> Shape = GentlestShapeOf(PieceCount);
		if (!Shape)
		{
			continue;
		}
		if (!Best || Shape->IsBetterThan(*Best))
		{
			Best = Shape;
		}
		if (Shape->bEndsTuckUnder && Shape->LargestStep <= TargetStep + FSideViewGap::AngleTolerance)
		{
			break;
		}
	}
	return Best;
}

TOptional<FSideShape> FStretchedPieceSolver::FindLandingShape() const
{
	const TOptional<FStretchedShape> Shape = FindGentlestShape();
	if (!Shape || Shape->LargestStep > Gap.LargestAllowedStep + FSideViewGap::AngleTolerance)
	{
		return {};
	}
	FSideShape SideShape{Shape->PieceTilts(Gap, 0.0), Shape->StretchedLength, Shape->Summarize()};
	if (!SideShape.LayOver(Gap).LandsOn(Gap.EndPoint()))
	{
		return {};
	}
	return SideShape;
}
