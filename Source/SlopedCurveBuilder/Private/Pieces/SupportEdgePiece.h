#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"
#include "Pieces/SnappedEdge.h"

struct FSupportEdgePiece
{
	static FTransform Lying(const FSupportEdge &Edge, const FVector &PathDirection, bool bAheadOfEdge, const FPieceSize &Size);
	static FTransform StandingUp(const FSnappedEdge &Edge, const FPieceSize &Size);
};
