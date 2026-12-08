#pragma once

#include "CoreMinimal.h"
#include "Geometry/PieceSize.h"
#include "Geometry/SlopeProblem.h"

enum class ECurvePlacement : uint8
{
	Vertical,
	HorizontalLeft,
	HorizontalRight,
};

struct FJCurveRequest
{
	FVector StartPivot = FVector::ZeroVector;
	double YawDegrees = 0.0;
	int32 ExitSide = 0;
	int32 ReachInFoundations = 1;
	int32 BendInFoundations = 1;
	double EndDrop = 0.0;
	int32 LaneCount = 1;
	bool bBendsBackOver = false;
	bool bOpensDown = false;
	ECurvePlacement Placement = ECurvePlacement::Vertical;
	FPieceSize PieceSize;

	FVector Direction() const;
	FVector TowardEnd() const { return FormsArch() ? -Direction() : Direction(); }
	bool Climbs() const { return EndDrop < 0.0; }
	bool IsHorizontal() const { return Placement != ECurvePlacement::Vertical; }
	bool FormsArch() const { return bBendsBackOver && bOpensDown && !IsHorizontal(); }
	int32 BendCountAlongPath() const { return bBendsBackOver ? 2 : 1; }
	FQuat TurnIntoPlace() const;
	ESlopeProblem TooShortProblem() const;
	bool IsWithinLimits() const;

	bool operator==(const FJCurveRequest& Other) const;
	friend FArchive& operator<<(FArchive& Archive, FJCurveRequest& Request);
};
