#pragma once

#include "CoreMinimal.h"
#include "Geometry/SideView.h"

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

	FTransform ToWorld(const FVector& Origin, const FVector& Along, const FQuat& Heading, double FoundationLength) const;
};

struct FSideLayout
{
	TArray<FSidePose> Poses;
	FVector2D End = FVector2D::ZeroVector;

	bool LandsOn(const FVector2D& Target, double Tolerance) const;
	void ContinueStraight(double Tilt, double PieceLength, int32 PieceCount, double FoundationHeight);
};

class FSideProfile
{
public:
	static FSideProfile WholeFoundations(TConstArrayView<double> Tilts, const FSideViewGap& Gap, int32 SpareJoint, double Spare);
	static FSideProfile StretchedFoundations(TConstArrayView<double> Tilts, const FSideViewGap& Gap, double VisibleLength);

	FSideLayout Lay() const;

private:
	FSideProfile(TConstArrayView<double> Tilts, const FSideViewGap& Gap);

	TArray<FSidePiece> Pieces;
	double FoundationHeight = 100.0;
};
