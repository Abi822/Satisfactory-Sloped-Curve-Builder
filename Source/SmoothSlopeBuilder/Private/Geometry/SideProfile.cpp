#include "Geometry/SideProfile.h"

FTransform FSidePose::ToWorld(const FVector& Origin, const FVector& Along, const FQuat& Heading, double FoundationLength) const
{
	const FVector Location = Origin + Along * Pivot.X - FVector::UpVector * Pivot.Y;
	const FVector TiltAxis = FVector::CrossProduct(FVector::UpVector, Along);
	return FTransform(FQuat(TiltAxis, Tilt) * Heading, Location, FVector(Length / FoundationLength, 1.0, 1.0));
}

bool FSideLayout::LandsOn(const FVector2D& Target, double Tolerance) const
{
	return FMath::IsNearlyEqual(End.X, Target.X, Tolerance) && FMath::IsNearlyEqual(End.Y, Target.Y, Tolerance);
}

void FSideLayout::ContinueStraight(double Tilt, double PieceLength, int32 PieceCount, double FoundationHeight)
{
	const FVector2D Along = FSideDirection::Along(Tilt);
	for (int32 Piece = 0; Piece < PieceCount; ++Piece)
	{
		FSidePose& Pose = Poses.AddDefaulted_GetRef();
		Pose.Pivot = End + (0.5 * PieceLength) * Along + (0.5 * FoundationHeight) * FSideDirection::IntoPiece(Tilt);
		Pose.Tilt = Tilt;
		Pose.Length = PieceLength;
		End += PieceLength * Along;
	}
}

FSideProfile::FSideProfile(TConstArrayView<double> Tilts, const FSideViewGap& Gap)
	: FoundationHeight(Gap.FoundationHeight)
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

FSideProfile FSideProfile::WholeFoundations(TConstArrayView<double> Tilts, const FSideViewGap& Gap, int32 SpareJoint, double Spare)
{
	FSideProfile Profile(Tilts, Gap);
	for (FSidePiece& Piece : Profile.Pieces)
	{
		Piece.Length = Gap.FoundationLength;
	}
	if (Profile.Pieces.IsValidIndex(SpareJoint))
	{
		Profile.Pieces[SpareJoint].TuckedForward = Spare;
	}
	return Profile;
}

FSideProfile FSideProfile::StretchedFoundations(TConstArrayView<double> Tilts, const FSideViewGap& Gap, double VisibleLength)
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
		Pose.Pivot = TopCentre + (0.5 * FoundationHeight) * FSideDirection::IntoPiece(Piece.Tilt);
		Pose.Tilt = Piece.Tilt;
		Pose.Length = Piece.Length;

		Joint += Piece.VisibleLength() * Along;
	}
	Layout.End = Joint;
	return Layout;
}
