#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"
#include "Pieces/AimedSupport.h"

struct FSupportEdgePiece
{
	static FTransform Lying(const FSupportEdge& Edge, const FVector& PathDirection, bool bAheadOfEdge, const FPieceSize& Size);
	static FTransform StandingUp(const FSupportEdge& Edge, const FVector& PathDirection, double UprightInset, const FPieceSize& Size);
};
