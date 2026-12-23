#include "Geometry/Slope/SmoothSlopeSolver.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/RootSearch.h"

namespace SmoothSlopeSolverLimits
{
	constexpr double LandingTolerance = 1.e-4;
	constexpr int32 MostExtraPieces = 2;
	constexpr int32 FewestMiddlePieces = 2;
}

FSmoothSlopeSolver::FSmoothSlopeSolver(const FSideViewGap &InGap)
	: Gap(InGap)
{
	Gap.StartTilt = FMath::Max(Gap.StartTilt, 0.0);
	Gap.EndTilt = FMath::Max(Gap.EndTilt, 0.0);
}

double FSmoothSlopeSolver::MiddleDipFor(double EaseInStep, double EaseOutStep)
{
	return FMath::Min(
		FMath::DegreesToRadians(FBuildLimits::MiddleDipDegrees),
		0.5 * FMath::Max(FMath::Abs(EaseInStep), FMath::Abs(EaseOutStep)));
}

FSmoothSlopeSolver::FLanding FSmoothSlopeSolver::MeasureLanding(const FTiltShape &Shape) const
{
	const int32 EaseOutSteps = Shape.EaseOutSteps();
	const double EaseInStep = Shape.EaseInStep(Gap);
	const double EaseOutStep = Shape.EaseOutStep(Gap);
	const double MiddleDip = MiddleDipFor(EaseInStep, EaseOutStep);
	const double Peak = Shape.PeakTilt;
	const double DippedPeak = Peak - MiddleDip;
	const int32 MiddleAtPeak = Shape.MiddleAtPeakCount();
	const int32 MiddleDipped = Shape.MiddleCount - MiddleAtPeak;

	const FVector2D EaseInReach = FSideDirection::SumAlongSteps(Gap.StartTilt, EaseInStep, Shape.EaseInSteps - 1);
	const FVector2D EaseOutReach = FSideDirection::SumAlongSteps(Peak, EaseOutStep, EaseOutSteps - 1);
	FVector2D Reach = Gap.PieceLength * (EaseInReach + MiddleAtPeak * FSideDirection::Along(Peak) + MiddleDipped * FSideDirection::Along(DippedPeak) + EaseOutReach);

	if (EaseInStep < 0.0)
	{
		Reach -= Gap.TuckLength(-EaseInStep) * EaseInReach;
	}
	const double BendIntoEaseOut = -EaseOutStep - MiddleDip;
	if (EaseOutSteps > 1 && BendIntoEaseOut > 0.0)
	{
		Reach -= Gap.TuckLength(BendIntoEaseOut) * FSideDirection::Along(DippedPeak);
	}
	if (EaseOutStep < 0.0 && EaseOutSteps > 2)
	{
		Reach -= Gap.TuckLength(-EaseOutStep) * FSideDirection::SumAlongSteps(Peak, EaseOutStep, EaseOutSteps - 2);
	}

	FLanding Landing;
	const double FirstTilt = Gap.StartTilt + EaseInStep;
	const double LastTilt = EaseOutSteps > 1 ? Gap.EndTilt - EaseOutStep : DippedPeak;
	const double StartOpening = Gap.OpeningAtStart(FirstTilt);
	if (StartOpening > 0.0)
	{
		Landing.bEndsTuckUnder = Landing.bEndsTuckUnder && Gap.CanTuckUnderStart(FirstTilt);
		Reach -= Gap.TuckLength(StartOpening) * FSideDirection::Along(FirstTilt);
	}
	const double EndOpening = Gap.OpeningAtEnd(LastTilt);
	if (EndOpening > 0.0)
	{
		Landing.bEndsTuckUnder = Landing.bEndsTuckUnder && Gap.CanTuckUnderEnd(LastTilt);
		Reach -= Gap.TuckLength(EndOpening) * FSideDirection::Along(LastTilt);
	}

	Landing.Spare = (Reach.X - Gap.Span) / FMath::Cos(Peak);
	Landing.LargestStep = FMath::Max(FMath::Abs(EaseInStep), FMath::Abs(EaseOutStep));
	Landing.Miss = Reach.Y - Landing.Spare * FMath::Sin(Peak) - Gap.Drop;
	return Landing;
}

bool FSmoothSlopeSolver::SolvePeakTilt(FSlopeShape &Shape) const
{
	const auto MissAt = [this, &Shape](double Peak) -> TOptional<double>
	{
		Shape.PeakTilt = Peak;
		return MeasureLanding(Shape).Miss;
	};
	const TOptional<double> Peak = FRootSearch::Between(MissAt, 0.0, Gap.HighestPeakTilt, SmoothSlopeSolverLimits::LandingTolerance);
	if (!Peak)
	{
		return false;
	}

	Shape.PeakTilt = *Peak;
	const FLanding Landing = MeasureLanding(Shape);
	Shape.HiddenSpare = Landing.Spare;
	Shape.LargestStep = Landing.LargestStep;
	return Landing.bEndsTuckUnder && Landing.Spare >= 0.0 && Landing.Spare <= Gap.PieceLength;
}

int32 FSmoothSlopeSolver::LikelyEaseInSteps(int32 EaseSteps) const
{
	const double LikelyPeak = FMath::Max3(Gap.StraightTilt(), Gap.StartTilt, Gap.EndTilt);
	const double EaseInWeight = FMath::Abs(LikelyPeak - Gap.StartTilt);
	const double EaseOutWeight = FMath::Abs(Gap.EndTilt - LikelyPeak);
	const double EaseInShare = EaseSteps * EaseInWeight / FMath::Max(EaseInWeight + EaseOutWeight, 1.e-9);
	return FMath::Clamp(FMath::RoundToInt(EaseInShare), 1, EaseSteps - 1);
}

double FSmoothSlopeSolver::SmallestPossibleStep(int32 EaseInSteps, int32 EaseOutSteps) const
{
	const double MeanTilt = Gap.StraightTilt();
	const double EvenStep = FMath::Abs(Gap.EndTilt - Gap.StartTilt) / (EaseInSteps + EaseOutSteps);
	if (MeanTilt <= FMath::Max(Gap.StartTilt, Gap.EndTilt))
	{
		return EvenStep;
	}
	return FMath::Max3(EvenStep, (MeanTilt - Gap.StartTilt) / EaseInSteps, (MeanTilt - Gap.EndTilt) / EaseOutSteps);
}

bool FSmoothSlopeSolver::ImproveWithMiddle(int32 PieceCount, int32 MiddleCount, TOptional<FSlopeShape> &Best) const
{
	const int32 EaseSteps = PieceCount - MiddleCount + 2;
	const int32 LikelyEaseIn = LikelyEaseInSteps(EaseSteps);
	bool bTriedAny = false;
	for (int32 Attempt = 0; Attempt < 2 * EaseSteps; ++Attempt)
	{
		const int32 StepsAway = (Attempt + 1) / 2;
		const int32 EaseInSteps = Attempt % 2 == 1 ? LikelyEaseIn - StepsAway : LikelyEaseIn + StepsAway;
		if (EaseInSteps < 1 || EaseInSteps > EaseSteps - 1)
		{
			continue;
		}
		if (Best && SmallestPossibleStep(EaseInSteps, EaseSteps - EaseInSteps) >= Best->LargestStep)
		{
			continue;
		}
		bTriedAny = true;

		FSlopeShape Candidate;
		Candidate.PieceCount = PieceCount;
		Candidate.MiddleCount = MiddleCount;
		Candidate.EaseInSteps = EaseInSteps;
		if (SolvePeakTilt(Candidate) && (!Best || Candidate.LargestStep < Best->LargestStep))
		{
			Best = Candidate;
		}
	}
	return bTriedAny;
}

TOptional<FSlopeShape> FSmoothSlopeSolver::GentlestShapeOf(int32 PieceCount) const
{
	TOptional<FSlopeShape> Best;
	for (int32 MiddleCount = SmoothSlopeSolverLimits::FewestMiddlePieces; MiddleCount <= PieceCount; ++MiddleCount)
	{
		const bool bTriedAny = ImproveWithMiddle(PieceCount, MiddleCount, Best);
		if (Best && !bTriedAny)
		{
			break;
		}
	}
	return Best;
}

TOptional<FSlopeShape> FSmoothSlopeSolver::FindGentlestShape() const
{
	const int32 FewestPieces = FMath::Max(FMath::FloorToInt(Gap.Span / Gap.PieceLength + 1.e-6) + 1, SmoothSlopeSolverLimits::FewestMiddlePieces);
	for (int32 ExtraPieces = 0; ExtraPieces <= SmoothSlopeSolverLimits::MostExtraPieces; ++ExtraPieces)
	{
		if (const TOptional<FSlopeShape> Shape = GentlestShapeOf(FewestPieces + ExtraPieces))
		{
			return Shape;
		}
	}
	return {};
}

FSideLayout FSmoothSlopeSolver::LayOut(const FSlopeShape &Shape) const
{
	const double MiddleDip = MiddleDipFor(Shape.EaseInStep(Gap), Shape.EaseOutStep(Gap));
	return FSideProfile::WholePieces(Shape.PieceTilts(Gap, MiddleDip), Gap, Shape.SpareJoint(), Shape.HiddenSpare).Lay();
}
