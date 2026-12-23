#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"
#include "Pieces/SnappedEdge.h"

struct FSupportEdgePiece
{
	static FTransform LyingAhead(const FSupportEdge &Edge, const FVector &PathDirection, const FPieceSize &Size);
	static FTransform LyingBehind(const FSupportEdge &Edge, const FVector &PathDirection, const FPieceSize &Size);
	static FTransform StandingUp(const FSnappedEdge &Edge, const FPieceSize &Size);

private:
	static FTransform LyingAt(const FSupportEdge &Edge, const FVector &PathDirection, double AheadSign, const FPieceSize &Size);
};
