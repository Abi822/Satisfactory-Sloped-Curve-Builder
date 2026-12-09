#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/BuildProblem.h"
#include "Geometry/Common/PlacedStartRequest.h"

enum class ECurvePlacement : uint8
{
	Vertical,
	HorizontalLeft,
	HorizontalRight,
};

struct FCurveRequest : FPlacedStartRequest
{
	int32 ReachInPieces = 1;
	int32 BendInPieces = 1;
	double EndDrop = 0.0;
	bool bBendsBackOver = false;
	bool bOpensDown = false;
	ECurvePlacement Placement = ECurvePlacement::Vertical;

	FVector TowardEnd() const { return FormsArch() ? -Direction() : Direction(); }
	bool Climbs() const { return EndDrop < 0.0; }
	bool IsHorizontal() const { return Placement != ECurvePlacement::Vertical; }
	bool FormsArch() const { return bBendsBackOver && bOpensDown && !IsHorizontal(); }
	int32 BendCountAlongPath() const { return bBendsBackOver ? 2 : 1; }
	FQuat TurnIntoPlace() const;
	EBuildProblem TooShortProblem() const;
	bool IsWithinLimits() const;

	bool operator==(const FCurveRequest &Other) const;
	friend FArchive &operator<<(FArchive &Archive, FCurveRequest &Request);
};
