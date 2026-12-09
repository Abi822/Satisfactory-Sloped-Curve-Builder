#include "Geometry/Common/SideProfile.h"

bool FSideLayout::LandsOn(const FVector2D& Target, double Tolerance) const
{
	return FMath::IsNearlyEqual(End.X, Target.X, Tolerance) && FMath::IsNearlyEqual(End.Y, Target.Y, Tolerance);
}

void FSideLayout::ContinueStraight(double Tilt, double StraightLength, int32 StraightCount, double PieceThickness)
{
	const FVector2D Along = FSideDirection::Along(Tilt);
	for (int32 Straight = 0; Straight < StraightCount; ++Straight)
	{
		FSidePose& Pose = Poses.AddDefaulted_GetRef();
		Pose.Pivot = End + (0.5 * StraightLength) * Along + (0.5 * PieceThickness) * FSideDirection::IntoPiece(Tilt);
		Pose.Tilt = Tilt;
		Pose.Length = StraightLength;
		End += StraightLength * Along;
	}
}

FSideProfile::FSideProfile(TConstArrayView<double> Tilts, const FSideViewGap& Gap)
	: PieceThickness(Gap.PieceThickness)
{
	constexpr double SmallestTuckAngle = 1.e-12;

	for (const double Tilt : Tilts)
	{
		Pieces.Add(FSidePiece{Tilt});
	}
	if (Pieces.IsEmpty())
	{
		return;
	}

	FSidePiece& First = Pieces[0];
	const double StartOpening = Gap.OpeningAtStart(First.Tilt);
	if (StartOpening > SmallestTuckAngle && Gap.CanTuckUnderStart(First.Tilt))
	{
		First.TuckedBack = Gap.TuckLength(StartOpening);
	}

	for (int32 Index = 0; Index + 1 < Pieces.Num(); ++Index)
	{
		const double Bend = Pieces[Index].Tilt - Pieces[Index + 1].Tilt;
		if (Bend <= SmallestTuckAngle)
		{
			continue;
		}
		if (Gap.bSharesSagOverlap)
		{
			const double SharedTuck = Gap.TuckLength(0.5 * Bend);
			Pieces[Index].TuckedForward += SharedTuck;
			Pieces[Index + 1].TuckedBack += SharedTuck;
		}
		else
		{
			Pieces[Index].TuckedForward += Gap.TuckLength(Bend);
		}
	}

	FSidePiece& Last = Pieces.Last();
	const double EndOpening = Gap.OpeningAtEnd(Last.Tilt);
	if (EndOpening > SmallestTuckAngle && Gap.CanTuckUnderEnd(Last.Tilt))
	{
		Last.TuckedForward += Gap.TuckLength(EndOpening);
	}
}

FSideProfile FSideProfile::WholePieces(TConstArrayView<double> Tilts, const FSideViewGap& Gap, int32 SpareJoint, double Spare)
{
	FSideProfile Profile(Tilts, Gap);
	for (FSidePiece& Piece : Profile.Pieces)
	{
		Piece.Length = Gap.PieceLength;
	}
	if (Profile.Pieces.IsValidIndex(SpareJoint))
	{
		Profile.Pieces[SpareJoint].TuckedForward = Spare;
	}
	return Profile;
}

FSideProfile FSideProfile::StretchedPieces(TConstArrayView<double> Tilts, const FSideViewGap& Gap, double VisibleLength)
{
	FSideProfile Profile(Tilts, Gap);
	for (FSidePiece& Piece : Profile.Pieces)
	{
		Piece.Length = VisibleLength + Piece.TuckedBack + Piece.TuckedForward;
	}
	return Profile;
}

FSideLayout FSideProfile::Lay() const
{
	FSideLayout Layout;
	Layout.Poses.Reserve(Pieces.Num());
	FVector2D Joint = FVector2D::ZeroVector;
	for (const FSidePiece& Piece : Pieces)
	{
		const FVector2D Along = FSideDirection::Along(Piece.Tilt);
		const FVector2D TopCentre = Joint + (0.5 * Piece.Length - Piece.TuckedBack) * Along;

		FSidePose& Pose = Layout.Poses.AddDefaulted_GetRef();
		Pose.Pivot = TopCentre + (0.5 * PieceThickness) * FSideDirection::IntoPiece(Piece.Tilt);
		Pose.Tilt = Piece.Tilt;
		Pose.Length = Piece.Length;

		Joint += Piece.VisibleLength() * Along;
	}
	Layout.End = Joint;
	return Layout;
}
