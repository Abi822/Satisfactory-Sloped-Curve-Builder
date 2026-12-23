#include "Geometry/Common/BuildPlan.h"

void FShapeSummary::NoteScale(double Scale)
{
	ShortestScale = FMath::Min(ShortestScale, Scale);
	LongestScale = FMath::Max(LongestScale, Scale);
}

FBuildPlan FBuildPlan::Failed(EBuildProblem Problem)
{
	FBuildPlan Plan;
	Plan.Problem = Problem;
	return Plan;
}

void FBuildPlan::AddLane(TConstArrayView<FTransform> Lane, const FVector &Offset)
{
	for (int32 Index = 0; Index < Lane.Num(); ++Index)
	{
		FPlannedPiece &Piece = Pieces.AddDefaulted_GetRef();
		Piece.Transform = Lane[Index];
		Piece.Transform.AddToTranslation(Offset);
		Piece.bIsSecondOfPair = Index % 2 == 1;
		Summary.NoteScale(Piece.Transform.GetScale3D().X);
	}
}
