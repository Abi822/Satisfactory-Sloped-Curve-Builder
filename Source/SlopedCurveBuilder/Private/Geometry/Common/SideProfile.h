#pragma once

#include "CoreMinimal.h"
#include "Geometry/Common/SideView.h"

struct FSidePiece
{
	double Tilt = 0.0;
	double Length = 0.0;
	double TuckedBack = 0.0;
	double TuckedForward = 0.0;

	double VisibleLength() const { return Length - TuckedBack - TuckedForward; }
};

struct FSidePose
{
	FVector2D Pivot = FVector2D::ZeroVector;
	double Tilt = 0.0;
	double Length = 0.0;
};

struct FSideLayout
{
	TArray<FSidePose> Poses;
	FVector2D End = FVector2D::ZeroVector;

	bool LandsOn(const FVector2D &Target) const;
	void AddPiece(const FSidePiece &Piece, double PieceThickness);
	void ContinueStraight(double Tilt, double StraightLength, int32 StraightCount, double PieceThickness);
};

class FSideProfile
{
public:
	static FSideProfile WholePieces(TConstArrayView<double> Tilts, const FSideViewGap &Gap, int32 SpareJoint, double Spare);
	static FSideProfile StretchedPieces(TConstArrayView<double> Tilts, const FSideViewGap &Gap, double VisibleLength);

	FSideLayout Lay() const;

private:
	FSideProfile(TConstArrayView<double> Tilts, const FSideViewGap &Gap);

	void TuckUnderStart(const FSideViewGap &Gap);
	void TuckUnderEnd(const FSideViewGap &Gap);
	static void TuckAtJoint(FSidePiece &Before, FSidePiece &After, const FSideViewGap &Gap);

	TArray<FSidePiece> Pieces;
	double PieceThickness = 100.0;
};
