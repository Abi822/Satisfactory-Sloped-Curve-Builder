#include "Placement/SmoothBridgeSession.h"

#include "BuildModes/PlacementProblems.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/Rounding.h"
#include "Geometry/SlopeLimits.h"
#include "Hologram/FGBuildableHologram.h"

void FSmoothBridgeSession::End()
{
	HiddenMeshes.Restore();
	TPlannedBuildModeSession::End();
}

bool FSmoothBridgeSession::CanPickAimedFoundation() const
{
	return AimedFoundation && (!AimedFoundation->IsRamp() || AimedFoundation->IsAimedAtTop());
}

bool FSmoothBridgeSession::PinHologramForCurrentStep()
{
	if (!IsHeldInPlace())
	{
		const AFGBuildableHologram* Owner = GetHologram();
		AimedFoundation = FAimedFoundation::FromHit(Owner ? Owner->GetWorld() : nullptr, LastHit);
	}

	if (Step == ESessionStep::ChoosingStart)
	{
		ResetPlan(CanPickAimedFoundation() ? ESlopeProblem::None : ESlopeProblem::BridgeStartNotAimed);
		if (!AimedFoundation)
		{
			return false;
		}
		PinHologramAt(AimedFoundation->GetTransform());
		return true;
	}

	if (!PickedFoundation)
	{
		ResetPlan(ESlopeProblem::BridgeEndNotAimed);
		return false;
	}
	UpdatePlanToAimedFoundation();
	PinHologramAt(PickedFoundation->GetTransform());
	return true;
}

FBridgeEnd FSmoothBridgeSession::RoundedBridgeEnd(const FFoundationEdge& Edge)
{
	FBridgeEnd End;
	End.TopEdge = FRounding::ToTenths(Edge.TopEdge);
	End.TiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.Tilt));
	End.FaceLeanDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.FaceLean));
	return End;
}

TOptional<FVector> FSmoothBridgeSession::EntryDirectionInto(const FAimedFoundation& EndFoundation, const FVector& Direction, const FVector& StartEdge)
{
	const FLevelDirections::FFourDirections EndSides = EndFoundation.LevelAxes();
	const FVector SideFacingStart = EndSides[FLevelDirections::IndexOfMostAligned(EndSides, StartEdge - EndFoundation.GetLocation())];
	const FVector EntryDirection = -SideFacingStart;
	const bool bEntersStraight = FVector::DotProduct(EntryDirection, Direction) > 0.999;
	const bool bEntersAcross = FMath::Abs(FVector::DotProduct(EntryDirection, FLevelDirections::RightOf(Direction))) > 0.999;
	if (bEntersStraight || bEntersAcross)
	{
		return EntryDirection;
	}
	return {};
}

int32 FSmoothBridgeSession::QuarterTurnsBetween(const FVector& Direction, const FVector& EntryDirection)
{
	const double Sideways = FVector::DotProduct(EntryDirection, FLevelDirections::RightOf(Direction));
	if (Sideways > 0.5)
	{
		return 1;
	}
	return Sideways < -0.5 ? -1 : 0;
}

void FSmoothBridgeSession::UpdatePlanToAimedFoundation()
{
	if (!AimedFoundation || AimedFoundation->GetLocation().Equals(PickedFoundation->GetLocation(), 1.0))
	{
		ResetPlan(ESlopeProblem::BridgeEndNotAimed);
		return;
	}

	const FVector ToEnd = AimedFoundation->GetLocation() - PickedFoundation->GetLocation();
	const FLevelDirections::FFourDirections Axes = PickedFoundation->LevelAxes();
	const FVector Direction = Axes[FLevelDirections::IndexOfMostAligned(Axes, ToEnd)];
	const TOptional<FFoundationEdge> StartEdge = Direction.IsNearlyZero() ? TOptional<FFoundationEdge>() : PickedFoundation->EdgeFacing(Direction, true);
	if (!StartEdge)
	{
		ResetPlan(ESlopeProblem::BridgeEndNotAimed);
		return;
	}

	const double EndOffAxis = FVector::DotProduct(ToEnd, FLevelDirections::RightOf(Direction));
	const bool bBendsSideways = FMath::Abs(EndOffAxis) > FSlopeLimits::BridgeInLineTolerance;
	const TOptional<FVector> EntryDirection = bBendsSideways ? EntryDirectionInto(*AimedFoundation, Direction, StartEdge->TopEdge) : Direction;
	const TOptional<FFoundationEdge> EndEdge = EntryDirection ? AimedFoundation->EdgeFacing(*EntryDirection, false) : TOptional<FFoundationEdge>();
	if (!EndEdge)
	{
		ResetPlan(ESlopeProblem::BridgeEndNotAimed);
		return;
	}

	FBridgeRequest Request;
	Request.YawDegrees = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	Request.Start = RoundedBridgeEnd(*StartEdge);
	Request.End = RoundedBridgeEnd(*EndEdge);
	Request.bBendsSideways = bBendsSideways;
	Request.EndQuarterTurns = QuarterTurnsBetween(Direction, *EntryDirection);
	Request.PieceSize = Piece.GetSize();
	if (!Request.IsWithinLimits())
	{
		ResetPlan(ESlopeProblem::BridgeEndNotAimed);
		return;
	}
	UpdatePlan(Request);
}

void FSmoothBridgeSession::CollectPreview(TArray<FTransform>& OutWorldTransforms)
{
	if (AFGBuildableHologram* Owner = GetHologram())
	{
		HiddenMeshes.Hide(*Owner);
	}

	const auto AddMarker = [&OutWorldTransforms](const FAimedFoundation& Marked)
	{
		const FTransform& Transform = Marked.GetTransform();
		OutWorldTransforms.Add(FTransform(Transform.GetRotation(), Transform.GetLocation(), Transform.GetScale3D() * 1.02));
	};

	if (Step == ESessionStep::ChoosingStart && !IsBuildRequested())
	{
		if (AimedFoundation)
		{
			AddMarker(*AimedFoundation);
		}
		return;
	}

	if (PickedFoundation)
	{
		AddMarker(*PickedFoundation);
	}
	for (const FPlannedFoundation& PlannedFoundation : Plan.Foundations)
	{
		OutWorldTransforms.Add(PlannedFoundation.Transform);
	}
	if (!IsBuildRequested() && AimedFoundation && Plan.Problem != ESlopeProblem::BridgeEndNotAimed)
	{
		AddMarker(*AimedFoundation);
	}
}

bool FSmoothBridgeSession::TryChooseStart()
{
	if (!CanPickAimedFoundation())
	{
		return false;
	}
	const FAimedFoundation Picked = *AimedFoundation;
	ReturnToStart();
	PickedFoundation = Picked;
	return true;
}

void FSmoothBridgeSession::ApplyPlacementMessages()
{
	AFGBuildableHologram* Owner = GetHologram();
	if (!Owner)
	{
		return;
	}

	TArray<TSubclassOf<UFGConstructDisqualifier>> GameProblems;
	Owner->GetConstructDisqualifiers(GameProblems);
	Owner->ResetConstructDisqualifiers();

	bool bHasProblem = false;
	for (const TSubclassOf<UFGConstructDisqualifier>& GameProblem : GameProblems)
	{
		if (GameProblem && GameProblem->IsChildOf(UFGCDUnaffordable::StaticClass()))
		{
			Owner->AddConstructDisqualifier(GameProblem);
			bHasProblem = true;
		}
	}
	if (const TSubclassOf<UFGConstructDisqualifier> BridgeProblem = FPlacementProblems::DisqualifierFor(Plan.Problem))
	{
		Owner->AddConstructDisqualifier(BridgeProblem);
		bHasProblem = true;
	}
	Owner->SetPlacementMaterialState(bHasProblem ? EHologramMaterialState::HMS_ERROR : EHologramMaterialState::HMS_OK);
}

FString FSmoothBridgeSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	const FBridgeRequest& Request = PlannedRequest;
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const TCHAR* BendDescription = !Request.bBendsSideways ? TEXT("straight")
		: Request.EndQuarterTurns != 0 ? TEXT("turns a corner") : TEXT("shifts sideways");
	return FString::Printf(
		TEXT("Smooth Bridge: built %d foundations of %s (%s, %.1f cm along, %.1f cm aside, %.1f cm down, %.2f to %.2f deg; %d/%d/%d, largest step %.3f deg, steepest %.3f deg, %.3f to %.3f long)"),
		Plan.Foundations.Num(), *BuildClassName(), BendDescription,
		FVector::DotProduct(Between, Request.Direction()), FVector::DotProduct(Between, FLevelDirections::RightOf(Request.Direction())),
		-Between.Z, Request.Start.TiltDegrees, Request.End.TiltDegrees,
		Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.ShortestScale, Shape.LongestScale);
}
