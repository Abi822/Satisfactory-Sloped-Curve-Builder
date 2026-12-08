#include "Geometry/SmoothSlopeSolver.h"

#include "Geometry/SlopeLimits.h"

double FSmoothSlopeSolver::MiddleDipFor(double EaseInStep, double EaseOutStep)
{
	return FMath::Min(
		FMath::DegreesToRadians(FSlopeLimits::MiddleDipDegrees),
		0.5 * FMath::Max(FMath::Abs(EaseInStep), FMath::Abs(EaseOutStep)));
}

FSmoothSlopeSolver::FLanding FSmoothSlopeSolver::MeasureLanding(const FTiltShape& Shape) const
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
	FVector2D Reach = Gap.FoundationLength * (EaseInReach
		+ MiddleAtPeak * FSideDirection::Along(Peak)
		+ MiddleDipped * FSideDirection::Along(DippedPeak)
		+ EaseOutReach);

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

bool FSmoothSlopeSolver::SolvePeakTilt(FSlopeShape& Shape) const
{
	const auto MissAt = [this, &Shape](double Peak)
	{
		Shape.PeakTilt = Peak;
		return MeasureLanding(Shape).Miss;
	};

	double Low = 0.0;
	double High = FMath::DegreesToRadians(FSlopeLimits::MaxPeakTiltDegrees);
	double MissLow = MissAt(Low);
	double MissHigh = MissAt(High);
	if ((MissLow > 0.0) == (MissHigh > 0.0))
	{
		return false;
	}

	double Peak = Low;
	int32 LastMovedSide = 0;
	for (int32 Iteration = 0; Iteration < 60; ++Iteration)
	{
		Peak = (Low * MissHigh - High * MissLow) / (MissHigh - MissLow);
		const double Miss = MissAt(Peak);
		if (FMath::Abs(Miss) < 1.e-4 || High - Low < 1.e-12)
		{
			break;
		}
		if ((Miss > 0.0) == (MissLow > 0.0))
		{
			Low = Peak;
			MissLow = Miss;
			if (LastMovedSide == -1)
			{
				MissHigh *= 0.5;
			}
			LastMovedSide = -1;
		}
		else
		{
			High = Peak;
			MissHigh = Miss;
			if (LastMovedSide == 1)
			{
				MissLow *= 0.5;
			}
			LastMovedSide = 1;
		}
	}

	Shape.PeakTilt = Peak;
	const FLanding Landing = MeasureLanding(Shape);
	Shape.HiddenSpare = Landing.Spare;
	Shape.LargestStep = Landing.LargestStep;
	return Landing.bEndsTuckUnder && Landing.Spare >= 0.0 && Landing.Spare <= Gap.FoundationLength;
}

TOptional<FSlopeShape> FSmoothSlopeSolver::FindGentlestShape() const
{
	const int32 FewestPieces = FMath::Max(FMath::FloorToInt(Gap.Span / Gap.FoundationLength + 1.e-6) + 1, 2);
	const double MeanGrade = FMath::Atan2(Gap.Drop, Gap.Span);
	const double SteeperEnd = FMath::Max(Gap.StartTilt, Gap.EndTilt);
	const double LikelyPeak = FMath::Max(MeanGrade, SteeperEnd);
	const double EaseInWeight = FMath::Abs(LikelyPeak - Gap.StartTilt);
	const double EaseOutWeight = FMath::Abs(Gap.EndTilt - LikelyPeak);

	TOptional<FSlopeShape> Best;
	for (int32 PieceCount = FewestPieces; PieceCount <= FewestPieces + 2; ++PieceCount)
	{
		for (int32 MiddleCount = 2; MiddleCount <= PieceCount; ++MiddleCount)
		{
			const int32 Steps = PieceCount - MiddleCount + 2;
			const double LikelyEaseInShare = Steps * EaseInWeight / FMath::Max(EaseInWeight + EaseOutWeight, 1.e-9);
			const int32 LikelyEaseIn = FMath::Clamp(FMath::RoundToInt(LikelyEaseInShare), 1, Steps - 1);
			bool bTriedAny = false;
			for (int32 Attempt = 0; Attempt < 2 * Steps; ++Attempt)
			{
				const int32 EaseInSteps = LikelyEaseIn + ((Attempt & 1) ? -(Attempt + 1) / 2 : Attempt / 2);
				if (EaseInSteps < 1 || EaseInSteps > Steps - 1)
				{
					continue;
				}
				const int32 EaseOutSteps = Steps - EaseInSteps;
				double LowestLargestStep = FMath::Abs(Gap.EndTilt - Gap.StartTilt) / Steps;
				if (MeanGrade > SteeperEnd)
				{
					LowestLargestStep = FMath::Max3(
						LowestLargestStep,
						(MeanGrade - Gap.StartTilt) / EaseInSteps,
						(MeanGrade - Gap.EndTilt) / EaseOutSteps);
				}
				if (Best && LowestLargestStep >= Best->LargestStep)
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
			if (Best && !bTriedAny)
			{
				break;
			}
		}
		if (Best)
		{
			return Best;
		}
	}
	return Best;
}

FSideProfile FSmoothSlopeSolver::ProfileOf(const FSlopeShape& Shape) const
{
	const double MiddleDip = MiddleDipFor(Shape.EaseInStep(Gap), Shape.EaseOutStep(Gap));
	return FSideProfile::WholeFoundations(Shape.PieceTilts(Gap, MiddleDip), Gap, Shape.SpareJoint(), Shape.HiddenSpare);
}
