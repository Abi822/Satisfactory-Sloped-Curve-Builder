#include "Geometry/Common/SideView.h"

void FSideViewGap::EndInQuarterTurn()
{
	EndTilt = UE_DOUBLE_HALF_PI;
	EndFaceLean = UE_DOUBLE_HALF_PI;
	LowestPeakTilt = 0.0;
	HighestPeakTilt = UE_DOUBLE_HALF_PI;
}

FVector2D FSideDirection::SumAlongSteps(double FromTilt, double Step, int32 Count)
{
	if (Count <= 0)
	{
		return FVector2D::ZeroVector;
	}
	const double HalfStep = 0.5 * Step;
	const double SinHalfStep = FMath::Sin(HalfStep);
	const bool bRunsStraight = FMath::Abs(SinHalfStep) < 1.e-12;
	const double Factor = bRunsStraight ? Count : FMath::Sin(Count * HalfStep) / SinHalfStep;
	return Factor * Along(FromTilt + (Count + 1) * HalfStep);
}

FShapeSummary FTiltShape::Summarize() const
{
	FShapeSummary Summary;
	Summary.TiltedCount = PieceCount;
	Summary.EaseInSteps = EaseInSteps;
	Summary.MiddleCount = MiddleCount;
	Summary.EaseOutSteps = EaseOutSteps();
	Summary.LargestStepDegrees = FMath::RadiansToDegrees(LargestStep);
	Summary.PeakTiltDegrees = FMath::RadiansToDegrees(PeakTilt);
	return Summary;
}

TArray<double> FTiltShape::PieceTilts(const FSideViewGap &Gap, double MiddleDip) const
{
	const double InStep = EaseInStep(Gap);
	const double OutStep = EaseOutStep(Gap);
	const int32 AtPeak = MiddleAtPeakCount();

	TArray<double> Tilts;
	Tilts.Reserve(PieceCount);
	for (int32 Step = 1; Step < EaseInSteps; ++Step)
	{
		Tilts.Add(Gap.StartTilt + Step * InStep);
	}
	for (int32 Middle = 0; Middle < MiddleCount; ++Middle)
	{
		Tilts.Add(Middle < AtPeak ? PeakTilt : PeakTilt - MiddleDip);
	}
	for (int32 Step = 1; Step < EaseOutSteps(); ++Step)
	{
		Tilts.Add(PeakTilt + Step * OutStep);
	}
	return Tilts;
}
