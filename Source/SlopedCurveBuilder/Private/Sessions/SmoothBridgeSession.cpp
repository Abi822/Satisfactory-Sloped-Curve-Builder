#include "Sessions/SmoothBridgeSession.h"
#include "BuildGun/PlacementProblems.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/Rounding.h"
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
		AimedFoundation = FAimedFoundation::FromHit(LastHit);
	}

	if (Step == ESessionStep::ChoosingStart)
	{
		ResetPlan(CanPickAimedFoundation() ? EBuildProblem::None : EBuildProblem::BridgeStartNotAimed);
		if (!AimedFoundation)
		{
			return false;
		}
		PinHologramAt(AimedFoundation->GetTransform());
		return true;
	}

	if (!PickedFoundation)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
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
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const FVector ToEnd = AimedFoundation->GetLocation() - PickedFoundation->GetLocation();
	const FLevelDirections::FFourDirections Axes = PickedFoundation->LevelAxes();
	const FVector Direction = Axes[FLevelDirections::IndexOfMostAligned(Axes, ToEnd)];
	TOptional<FFoundationEdge> StartEdge = Direction.IsNearlyZero() ? TOptional<FFoundationEdge>() : PickedFoundation->EdgeFacing(Direction, true);
	if (!StartEdge)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const double EndOffAxis = FVector::DotProduct(ToEnd, FLevelDirections::RightOf(Direction));
	const bool bBendsSideways = FMath::Abs(EndOffAxis) > FBuildLimits::BridgeInLineTolerance;
	const TOptional<FVector> EntryDirection = bBendsSideways ? EntryDirectionInto(*AimedFoundation, Direction, StartEdge->TopEdge) : Direction;
	TOptional<FFoundationEdge> EndEdge = EntryDirection ? AimedFoundation->EdgeFacing(*EntryDirection, false) : TOptional<FFoundationEdge>();
	if (!EndEdge)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const FVector StartRight = FLevelDirections::RightOf(Direction);
	const FVector EndRight = FLevelDirections::RightOf(*EntryDirection);
	const double Room = FMath::Min(RoomAcross(*PickedFoundation, StartRight), RoomAcross(*AimedFoundation, EndRight));
	const double Offset = FMath::Clamp(FVector::DotProduct(SpotOn(*PickedFoundation) - PickedFoundation->GetLocation(), StartRight), -Room, Room);
	StartEdge->TopEdge += StartRight * Offset;
	EndEdge->TopEdge += EndRight * Offset;
	LandingSpot = AimedFoundation->GetLocation() + EndRight * Offset;

	FBridgeRequest Request;
	Request.YawDegrees = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	Request.Start = RoundedBridgeEnd(*StartEdge);
	Request.End = RoundedBridgeEnd(*EndEdge);
	Request.bBendsSideways = bBendsSideways;
	Request.EndQuarterTurns = QuarterTurnsBetween(Direction, *EntryDirection);
	Request.PieceSize = Piece.GetSize();
	if (!Request.IsWithinLimits())
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}
	UpdatePlan(Request);
}

double FSmoothBridgeSession::RoomAcross(const FAimedFoundation& Foundation, const FVector& Across) const
{
	return FMath::Max(0.5 * (Foundation.SizeAlong(Across) - Piece.GetSize().ClampedWidth()), 0.0);
}

FVector FSmoothBridgeSession::SpotOn(const FAimedFoundation& Foundation) const
{
	const FVector Centre = Foundation.GetLocation();
	const FVector ToGridPoint = Foundation.GridPointNearAim(Piece.GetGridStep()) - Centre;
	const FLevelDirections::FFourDirections Axes = Foundation.LevelAxes();
	FVector Spot = Centre;
	for (const FVector& Axis : {Axes[0], Axes[2]})
	{
		const double Room = RoomAcross(Foundation, Axis);
		Spot += Axis * FMath::Clamp(FVector::DotProduct(ToGridPoint, Axis), -Room, Room);
	}
	return Spot;
}

FTransform FSmoothBridgeSession::MarkerAt(const FAimedFoundation& Foundation, const FVector& Spot) const
{
	const FTransform& Transform = Foundation.GetTransform();
	return FTransform(Transform.GetRotation(), Spot, Transform.GetScale3D() * 1.02);
}

void FSmoothBridgeSession::CollectPreview(TArray<FTransform>& OutWorldTransforms)
{
	if (AFGBuildableHologram* Owner = GetHologram())
	{
		HiddenMeshes.Hide(*Owner);
	}

	if (Step == ESessionStep::ChoosingStart && !IsBuildRequested())
	{
		if (AimedFoundation)
		{
			OutWorldTransforms.Add(MarkerAt(*AimedFoundation, SpotOn(*AimedFoundation)));
		}
		return;
	}

	if (PickedFoundation)
	{
		OutWorldTransforms.Add(MarkerAt(*PickedFoundation, SpotOn(*PickedFoundation)));
	}
	for (const FPlannedPiece& PlannedPiece : Plan.Pieces)
	{
		OutWorldTransforms.Add(Piece.ToBuildable(PlannedPiece));
	}
	if (!IsBuildRequested() && AimedFoundation && Plan.Problem != EBuildProblem::BridgeEndNotAimed)
	{
		OutWorldTransforms.Add(MarkerAt(*AimedFoundation, LandingSpot));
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
		TEXT("Smooth Bridge: built %d pieces of %s (%s, %.1f cm along, %.1f cm aside, %.1f cm down, %.2f to %.2f deg; %d/%d/%d, largest step %.3f deg, steepest %.3f deg, %.3f to %.3f long)"),
		Plan.Pieces.Num(), *BuildClassName(), BendDescription,
		FVector::DotProduct(Between, Request.Direction()), FVector::DotProduct(Between, FLevelDirections::RightOf(Request.Direction())),
		-Between.Z, Request.Start.TiltDegrees, Request.End.TiltDegrees,
		Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.ShortestScale, Shape.LongestScale);
}
