#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/PieceSize.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/StartPose.h"

class FBuildPiece;

struct FSnappedEdge
{
	FVector Outward = FVector::ZeroVector;
	FSupportEdge Edge;
	double UprightInset = 0.0;

	static TOptional<FSnappedEdge> On(const FAimedSupport &Support, const TOptional<FTransform> &VanillaWall, double ExtentAlongEdge, const FBuildPiece &Piece);

	FSnappedEdge MovedBy(const FVector &Nudge) const;
	FVector CentreOfPiece(EStartPose Pose, const FPieceSize &Size) const;

private:
	static TOptional<FSnappedEdge> UnderVanillaWall(const FAimedSupport &Support, const FTransform &VanillaWall);
	static TOptional<FSnappedEdge> NearAim(const FAimedSupport &Support, double ExtentAlongEdge, const FBuildPiece &Piece);
};
