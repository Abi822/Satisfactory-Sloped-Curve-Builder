#include "Geometry/Common/SideProfile.h"

namespace SideProfileLimits
{
	constexpr double LandingTolerance = 1.0;
	constexpr double SmallestTuckAngle = 1.e-12;
}

bool FSideLayout::LandsOn(const FVector2D &Target) const
{
	return End.Equals(Target, SideProfileLimits::LandingTolerance);
}

void FSideLayout::AddPiece(const FSidePiece &Piece, double PieceThickness)
{
	const FVector2D Along = FSideDirection::Along(Piece.Tilt);
	const FVector2D TopCentre = End + (0.5 * Piece.Length - Piece.TuckedBack) * Along;

	FSidePose &Pose = Poses.AddDefaulted_GetRef();
	Pose.Pivot = TopCentre + (0.5 * PieceThickness) * FSideDirection::IntoPiece(Piece.Tilt);
	Pose.Tilt = Piece.Tilt;
	Pose.Length = Piece.Length;

	End += Piece.VisibleLength() * Along;
}

void FSideLayout::ContinueStraight(double Tilt, double StraightLength, int32 StraightCount, double PieceThickness)
{
	for (int32 Straight = 0; Straight < StraightCount; ++Straight)
	{
		AddPiece(FSidePiece{Tilt, StraightLength}, PieceThickness);
	}
}

FSideProfile::FSideProfile(TConstArrayView<double> Tilts, const FSideViewGap &Gap)
	: PieceThickness(Gap.PieceThickness)
{
	if (Tilts.IsEmpty())
	{
		return;
	}
	for (const double Tilt : Tilts)
	{
		Pieces.Add(FSidePiece{Tilt});
	}
	TuckUnderStart(Gap);
	for (int32 Index = 0; Index + 1 < Pieces.Num(); ++Index)
	{
		TuckAtJoint(Pieces[Index], Pieces[Index + 1], Gap);
	}
	TuckUnderEnd(Gap);
}

void FSideProfile::TuckUnderStart(const FSideViewGap &Gap)
{
	FSidePiece &First = Pieces[0];
	const double Opening = Gap.OpeningAtStart(First.Tilt);
	if (Opening > SideProfileLimits::SmallestTuckAngle && Gap.CanTuckUnderStart(First.Tilt))
	{
		First.TuckedBack = Gap.TuckLength(Opening);
	}
}

void FSideProfile::TuckUnderEnd(const FSideViewGap &Gap)
{
	FSidePiece &Last = Pieces.Last();
	const double Opening = Gap.OpeningAtEnd(Last.Tilt);
	if (Opening > SideProfileLimits::SmallestTuckAngle && Gap.CanTuckUnderEnd(Last.Tilt))
	{
		Last.TuckedForward += Gap.TuckLength(Opening);
	}
}

void FSideProfile::TuckAtJoint(FSidePiece &Before, FSidePiece &After, const FSideViewGap &Gap)
{
	const double Bend = Before.Tilt - After.Tilt;
	if (Bend <= SideProfileLimits::SmallestTuckAngle)
	{
		return;
	}
	if (!Gap.bSharesSagOverlap)
	{
		Before.TuckedForward += Gap.TuckLength(Bend);
		return;
	}
	const double SharedTuck = Gap.TuckLength(0.5 * Bend);
	Before.TuckedForward += SharedTuck;
	After.TuckedBack += SharedTuck;
}

FSideProfile FSideProfile::WholePieces(TConstArrayView<double> Tilts, const FSideViewGap &Gap, int32 SpareJoint, double Spare)
{
	FSideProfile Profile(Tilts, Gap);
	for (FSidePiece &Piece : Profile.Pieces)
	{
		Piece.Length = Gap.PieceLength;
	}
	if (Profile.Pieces.IsValidIndex(SpareJoint))
	{
		Profile.Pieces[SpareJoint].TuckedForward = Spare;
	}
	return Profile;
}

FSideProfile FSideProfile::StretchedPieces(TConstArrayView<double> Tilts, const FSideViewGap &Gap, double VisibleLength)
{
	FSideProfile Profile(Tilts, Gap);
	for (FSidePiece &Piece : Profile.Pieces)
	{
		Piece.Length = VisibleLength + Piece.TuckedBack + Piece.TuckedForward;
	}
	return Profile;
}

FSideLayout FSideProfile::Lay() const
{
	FSideLayout Layout;
	Layout.Poses.Reserve(Pieces.Num());
	for (const FSidePiece &Piece : Pieces)
	{
		Layout.AddPiece(Piece, PieceThickness);
	}
	return Layout;
}
