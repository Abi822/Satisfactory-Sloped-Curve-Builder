#include "Geometry/Common/SideShape.h"

double FSideShape::DropAt(double Along) const
{
	FVector2D Joint = FVector2D::ZeroVector;
	for (const double Tilt : Tilts)
	{
		const FVector2D Next = Joint + VisibleLength * FSideDirection::Along(Tilt);
		if (Next.X >= Along && Next.X - Joint.X > UE_KINDA_SMALL_NUMBER)
		{
			const double Share = FMath::Clamp((Along - Joint.X) / (Next.X - Joint.X), 0.0, 1.0);
			return FMath::Lerp(Joint.Y, Next.Y, Share);
		}
		Joint = Next;
	}
	return Joint.Y;
}

double FSideShape::LargestStep(const FSideViewGap &Gap) const
{
	double Largest = 0.0;
	double PreviousTilt = Gap.StartTilt;
	for (const double Tilt : Tilts)
	{
		Largest = FMath::Max(Largest, FMath::Abs(Tilt - PreviousTilt));
		PreviousTilt = Tilt;
	}
	return FMath::Max(Largest, FMath::Abs(Gap.EndTilt - PreviousTilt));
}

double FSideShape::SteepestTilt() const
{
	double Steepest = 0.0;
	for (const double Tilt : Tilts)
	{
		Steepest = FMath::Max(Steepest, FMath::Abs(Tilt));
	}
	return Steepest;
}

double FSideShape::FirstStep(const FSideViewGap &Gap) const
{
	return Tilts.IsEmpty() ? 0.0 : FMath::Abs(Tilts[0] - Gap.StartTilt);
}

FSideLayout FSideShape::LayOver(const FSideViewGap &Gap) const
{
	return FSideProfile::StretchedPieces(Tilts, Gap, VisibleLength).Lay();
}
