#include "Geometry/Common/BowedPieceSolver.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/RootSearch.h"

namespace BowedPieceLimits
{
	constexpr double FarthestBend = 6.0 * UE_DOUBLE_PI;
	constexpr double FirstRiseStep = UE_DOUBLE_PI / 36.0;
	constexpr double AimTolerance = 1.e-10;
	constexpr double MiddleTolerance = 0.01;
	constexpr int32 FewestStartingPieces = 6;
	constexpr int32 PieceCountPasses = 3;
}

TOptional<double> FBowedPieceSolver::EvenlyTurningMiddleDrop(const FSideViewGap &Gap)
{
	const FBowedPieceSolver Solver(Gap, 0.0);
	const double PathLength = Gap.StraightDistance() * FMath::Max(1.0, 0.5 * FMath::Abs(Gap.EndTilt - Gap.StartTilt));
	const TOptional<FSideShape> Shape = Solver.ShapeWithRise(Solver.StartingPieceCount(PathLength, 1), 0.0);
	if (!Shape)
	{
		return {};
	}
	return Shape->DropAt(0.5 * Gap.Span);
}

int32 FBowedPieceSolver::StartingPieceCount(double PathLength, int32 FewestPieces) const
{
	const int32 NaturalCount = FMath::RoundToInt(PathLength / Gap.PieceLength);
	const int32 PieceCount = FMath::Max3<int32>(FewestPieces, NaturalCount, BowedPieceLimits::FewestStartingPieces);
	return FMath::Min(PieceCount, FBuildLimits::MaxLengthInPieces);
}

TArray<double> FBowedPieceSolver::TiltsOf(int32 PieceCount, double Rise, double Sag) const
{
	const double Steepest = FMath::DegreesToRadians(FBuildLimits::BridgeSteepestTiltDegrees);
	TArray<double> Tilts;
	Tilts.Reserve(PieceCount);
	for (int32 Piece = 1; Piece <= PieceCount; ++Piece)
	{
		const double Along = static_cast<double>(Piece) / (PieceCount + 1);
		const double Straight = FMath::Lerp(Gap.StartTilt, Gap.EndTilt, Along);
		const double Bow = Sag * FMath::Sin(UE_DOUBLE_PI * Along) - Rise * FMath::Sin(UE_DOUBLE_TWO_PI * Along);
		Tilts.Add(FMath::Clamp(Straight + Bow, -Steepest, Steepest));
	}
	return Tilts;
}

TOptional<double> FBowedPieceSolver::SagReachingEnd(int32 PieceCount, double Rise) const
{
	const double TargetTilt = Gap.StraightTilt();
	const auto AimErrorAt = [this, PieceCount, Rise, TargetTilt](double Sag) -> TOptional<double>
	{
		FVector2D Reach = FVector2D::ZeroVector;
		for (const double Tilt : TiltsOf(PieceCount, Rise, Sag))
		{
			Reach += FSideDirection::Along(Tilt);
		}
		return FMath::Atan2(Reach.Y, Reach.X) - TargetTilt;
	};
	return FRootSearch::Between(AimErrorAt, -BowedPieceLimits::FarthestBend, BowedPieceLimits::FarthestBend, BowedPieceLimits::AimTolerance);
}

TOptional<FSideShape> FBowedPieceSolver::ShapeWithRise(int32 PieceCount, double Rise) const
{
	const TOptional<double> Sag = SagReachingEnd(PieceCount, Rise);
	if (!Sag)
	{
		return {};
	}
	FSideShape Shape;
	Shape.Tilts = TiltsOf(PieceCount, Rise, *Sag);
	double ReachAlong = 0.0;
	for (const double Tilt : Shape.Tilts)
	{
		ReachAlong += FMath::Cos(Tilt);
	}
	if (ReachAlong < UE_KINDA_SMALL_NUMBER)
	{
		return {};
	}
	Shape.VisibleLength = Gap.Span / ReachAlong;
	return Shape;
}

TOptional<FSideShape> FBowedPieceSolver::ShapeThroughMiddle(int32 PieceCount) const
{
	const double MiddleAlong = 0.5 * Gap.Span;
	const auto MiddleErrorAt = [this, PieceCount, MiddleAlong](double Rise) -> TOptional<double>
	{
		const TOptional<FSideShape> Shape = ShapeWithRise(PieceCount, Rise);
		if (!Shape)
		{
			return {};
		}
		return Shape->DropAt(MiddleAlong) - MiddleDrop;
	};
	const TOptional<double> StraightError = MiddleErrorAt(0.0);
	if (!StraightError)
	{
		return {};
	}
	const double FirstStep = *StraightError > 0.0 ? BowedPieceLimits::FirstRiseStep : -BowedPieceLimits::FirstRiseStep;
	const TOptional<double> Rise = FRootSearch::OutwardFrom(MiddleErrorAt, 0.0, FirstStep, BowedPieceLimits::FarthestBend, BowedPieceLimits::MiddleTolerance);
	if (!Rise)
	{
		return {};
	}
	return ShapeWithRise(PieceCount, *Rise);
}

int32 FBowedPieceSolver::SmoothPieceCount(const FSideShape &Shape) const
{
	const int32 PieceCount = Shape.Tilts.Num();
	const double PathLength = Shape.VisibleLength * PieceCount;
	const int32 NaturalCount = FMath::Max(FMath::RoundToInt(PathLength / Gap.PieceLength), 1);
	const int32 MostPieces = FMath::Clamp(
		FMath::FloorToInt(PathLength / (FBuildLimits::BridgeShortestScale * Gap.PieceLength)),
		NaturalCount,
		FMath::Max(NaturalCount, FBuildLimits::MaxLengthInPieces));
	const double TargetStep = FMath::DegreesToRadians(FBuildLimits::BridgeTargetStepDegrees);
	const int32 CountForTargetStep = FMath::CeilToInt((PieceCount + 1) * Shape.LargestStep(Gap) / TargetStep) - 1;
	return FMath::Clamp(CountForTargetStep, NaturalCount, MostPieces);
}

TOptional<FSideShape> FBowedPieceSolver::ShapeWithEnoughPieces(int32 PieceCount) const
{
	TOptional<FSideShape> Shape = ShapeThroughMiddle(PieceCount);
	while (!Shape && PieceCount < FBuildLimits::MaxLengthInPieces)
	{
		PieceCount = FMath::Min(2 * PieceCount, FBuildLimits::MaxLengthInPieces);
		Shape = ShapeThroughMiddle(PieceCount);
	}
	return Shape;
}

TOptional<FSideShape> FBowedPieceSolver::ShapeWithSmoothCount(int32 PieceCount) const
{
	TOptional<FSideShape> Shape;
	for (int32 Pass = 0; Pass < BowedPieceLimits::PieceCountPasses; ++Pass)
	{
		Shape = ShapeWithEnoughPieces(PieceCount);
		if (!Shape)
		{
			return {};
		}
		PieceCount = SmoothPieceCount(*Shape);
		if (PieceCount == Shape->Tilts.Num())
		{
			break;
		}
	}
	return Shape;
}

TOptional<FSideShape> FBowedPieceSolver::FindSmoothestShape(int32 FewestPieces) const
{
	const double RoughPathLength = Gap.StraightDistance() + 2.0 * FMath::Abs(MiddleDrop - 0.5 * Gap.Drop);
	TOptional<FSideShape> Shape = ShapeWithSmoothCount(StartingPieceCount(RoughPathLength, FewestPieces));
	if (!Shape)
	{
		return {};
	}

	const double LargestStep = Shape->LargestStep(Gap);
	const bool bStepsGently = LargestStep <= Gap.LargestAllowedStep + FSideViewGap::AngleTolerance;
	const bool bStartsGently = Shape->FirstStep(Gap) <= Gap.LargestAllowedStartStep + FSideViewGap::AngleTolerance;
	if (!bStepsGently || !bStartsGently)
	{
		return {};
	}
	Shape->Summary.TiltedCount = Shape->Tilts.Num();
	Shape->Summary.LargestStepDegrees = FMath::RadiansToDegrees(LargestStep);
	Shape->Summary.PeakTiltDegrees = FMath::RadiansToDegrees(Shape->SteepestTilt());
	return Shape;
}
