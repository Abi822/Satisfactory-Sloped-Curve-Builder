#include "Geometry/Common/RootSearch.h"

namespace RootSearchLimits
{
	constexpr int32 MostTries = 80;
}

TOptional<double> FRootSearch::Between(FErrorAt ErrorAt, double Low, double High, double Tolerance)
{
	TOptional<double> LowError = ErrorAt(Low);
	TOptional<double> HighError = ErrorAt(High);
	if (!LowError || !HighError || *LowError * *HighError > 0.0)
	{
		return {};
	}
	int32 LastMovedSide = 0;
	double Guess = Low;
	for (int32 Try = 0; Try < RootSearchLimits::MostTries; ++Try)
	{
		const double ErrorGap = *HighError - *LowError;
		Guess = FMath::Abs(ErrorGap) > UE_DOUBLE_SMALL_NUMBER
					? (Low * *HighError - High * *LowError) / ErrorGap
					: 0.5 * (Low + High);
		if (Guess <= FMath::Min(Low, High) || Guess >= FMath::Max(Low, High))
		{
			Guess = 0.5 * (Low + High);
		}
		const TOptional<double> GuessError = ErrorAt(Guess);
		if (!GuessError)
		{
			return {};
		}
		if (FMath::Abs(*GuessError) <= Tolerance)
		{
			return Guess;
		}
		if (*GuessError * *HighError > 0.0)
		{
			High = Guess;
			HighError = GuessError;
			if (LastMovedSide == 1)
			{
				*LowError *= 0.5;
			}
			LastMovedSide = 1;
		}
		else
		{
			Low = Guess;
			LowError = GuessError;
			if (LastMovedSide == -1)
			{
				*HighError *= 0.5;
			}
			LastMovedSide = -1;
		}
	}
	return Guess;
}

TOptional<double> FRootSearch::OutwardFrom(FErrorAt ErrorAt, double Start, double FirstStep, double Farthest, double Tolerance)
{
	const TOptional<double> StartError = ErrorAt(Start);
	if (!StartError)
	{
		return {};
	}
	if (FMath::Abs(*StartError) <= Tolerance)
	{
		return Start;
	}
	double Previous = Start;
	double Step = FirstStep;
	while (FMath::Abs(Previous + Step - Start) <= Farthest)
	{
		const double Next = Previous + Step;
		const TOptional<double> NextError = ErrorAt(Next);
		if (!NextError)
		{
			return {};
		}
		if (*NextError * *StartError <= 0.0)
		{
			return Between(ErrorAt, Previous, Next, Tolerance);
		}
		Previous = Next;
		Step *= 2.0;
	}
	return {};
}
