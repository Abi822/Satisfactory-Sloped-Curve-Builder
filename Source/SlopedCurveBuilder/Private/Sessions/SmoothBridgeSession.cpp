#include "Sessions/SmoothBridgeSession.h"
#include "BuildGun/PlacementProblems.h"
#include "Choices/BuilderChoices.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/Rounding.h"
#include "Hologram/FGBuildableHologram.h"
#include "KeyPanel/KeyPanelRows.h"
#include "Pieces/SupportEdgePiece.h"

void FSmoothBridgeSession::End()
{
	HiddenMeshes.Restore();
	TPlannedBuildModeSession::End();
}

void FSmoothBridgeSession::AddKeyPanelRows(TArray<FKeyPanelRow>& OutRows) const
{
	TPlannedBuildModeSession::AddKeyPanelRows(OutRows);
	const FBuilderChoices& Choices = FBuilderChoices::Local();
	OutRows.Add(FKeyPanelRows::Lanes(Choices.GetWidth(), false));
	OutRows.Add(FKeyPanelRows::BridgeBend(Choices.GetBridgeMiddleLift() * FBuildLimits::EndHeightStep));
}

bool FSmoothBridgeSession::CanPickAimedSupport() const
{
	return AimedSupport && (!AimedSupport->IsRamp() || AimedSupport->IsAimedAtTop());
}

bool FSmoothBridgeSession::PinHologramForCurrentStep()
{
	if (!IsHeldInPlace())
	{
		AimedSupport = FAimedSupport::FromHit(LastHit);
	}

	if (Step == ESessionStep::ChoosingStart)
	{
		AimedEdge = AimedSupport && SnapsToChosenEdge(*AimedSupport) ? SnappedEdgeOn(*AimedSupport) : TOptional<FSnappedEdge>();
		ResetPlan(CanPickAimedSupport() ? EBuildProblem::None : EBuildProblem::BridgeStartNotAimed);
		if (!AimedSupport)
		{
			return false;
		}
		const TOptional<FTransform> EdgePiece = LeavingPieceOn(AimedEdge);
		const FTransform PinnedTransform = EdgePiece ? Piece.ToBuildable(*EdgePiece) : AimedSupport->GetTransform();
		StartPinnedLocation = PinnedTransform.GetLocation();
		PinHologramAt(PinnedTransform);
		return true;
	}

	if (!PickedSupport)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return false;
	}
	UpdatePlanToAimedSupport();
	PinHologramAt(PickedSupport->GetTransform());
	return true;
}

bool FSmoothBridgeSession::FollowLockedHologram()
{
	if (!PickedSupport)
	{
		return false;
	}
	const bool bHadPlannedRequest = bHasPlannedRequest;
	const FBridgeRequest RequestBefore = PlannedRequest;
	UpdatePlanToAimedSupport();
	return bHasPlannedRequest != bHadPlannedRequest || !(PlannedRequest == RequestBefore);
}

FBridgeEnd FSmoothBridgeSession::RoundedBridgeEnd(const FSupportEdge& Edge)
{
	FBridgeEnd End;
	End.TopEdge = FRounding::ToTenths(Edge.TopEdge);
	End.TiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.Tilt));
	End.FaceLeanDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.FaceLean));
	return End;
}

TOptional<FVector> FSmoothBridgeSession::EntryDirectionInto(const FAimedSupport& EndSupport, const FVector& Direction, const FVector& StartEdge)
{
	const FLevelDirections::FFourDirections EndSides = EndSupport.LeavingDirections();
	const FVector SideFacingStart = EndSides[FLevelDirections::IndexOfMostAligned(EndSides, StartEdge - EndSupport.GetLocation())];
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

void FSmoothBridgeSession::UpdatePlanToAimedSupport()
{
	StartEdgePiece.Reset();
	EndEdgePiece.Reset();
	if (!AimedSupport || AimedSupport->GetLocation().Equals(PickedSupport->GetLocation(), 1.0))
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const FVector ToEnd = AimedSupport->GetLocation() - PickedSupport->GetLocation();
	const FLevelDirections::FFourDirections Directions = PickedSupport->LeavingDirections();
	const bool bLeavesChosenEdge = PickedEdge && SnapsToChosenEdge(*PickedSupport);
	const FVector Direction = bLeavesChosenEdge
		? PickedEdge->Outward
		: Directions[FLevelDirections::IndexOfMostAligned(Directions, ToEnd)];
	TOptional<FSupportEdge> StartEdge = Direction.IsNearlyZero() ? TOptional<FSupportEdge>() : PickedSupport->EdgeFacing(Direction, true);
	if (!StartEdge)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const double EndOffAxis = FVector::DotProduct(ToEnd, FLevelDirections::RightOf(Direction));
	const bool bBendsSideways = FMath::Abs(EndOffAxis) > FBuildLimits::BridgeInLineTolerance;
	const TOptional<FVector> EntryDirection = bBendsSideways ? EntryDirectionInto(*AimedSupport, Direction, StartEdge->TopEdge) : Direction;
	TOptional<FSupportEdge> EndEdge = EntryDirection ? AimedSupport->EdgeFacing(*EntryDirection, false) : TOptional<FSupportEdge>();
	if (!EndEdge)
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}

	const FVector StartRight = FLevelDirections::RightOf(Direction);
	const FVector EndRight = FLevelDirections::RightOf(*EntryDirection);
	if (bLeavesChosenEdge)
	{
		const FVector StartShift = PickedEdge->Edge.TopEdge - StartEdge->TopEdge;
		const double SidewaysShift = FVector::DotProduct(StartShift, StartRight);
		StartEdge->TopEdge = PickedEdge->Edge.TopEdge;
		EndEdge->TopEdge += EndRight * SidewaysShift + FVector::UpVector * StartShift.Z;
		LandingSpot = AimedSupport->GetLocation() + EndRight * SidewaysShift;
	}
	else
	{
		const double Room = FMath::Min(RoomAcross(*PickedSupport, StartRight), RoomAcross(*AimedSupport, EndRight));
		const double Offset = FMath::Clamp(FVector::DotProduct(SpotOn(*PickedSupport) - PickedSupport->GetLocation(), StartRight), -Room, Room);
		StartEdge->TopEdge += StartRight * Offset;
		EndEdge->TopEdge += EndRight * Offset;
		LandingSpot = AimedSupport->GetLocation() + EndRight * Offset;
	}
	StartEdgePiece = LeavingPieceAt(*StartEdge, Direction, StartUprightInset());
	EndEdgePiece = ArrivingPieceAt(*EndEdge, *EntryDirection);

	FBuilderChoices& Choices = FBuilderChoices::Local();
	Choices.LimitBridgeMiddleLift(FMath::CeilToInt(FVector::Dist(StartEdge->TopEdge, EndEdge->TopEdge) / FBuildLimits::EndHeightStep));

	FBridgeRequest Request;
	Request.YawDegrees = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	Request.Start = RoundedBridgeEnd(*StartEdge);
	Request.End = RoundedBridgeEnd(*EndEdge);
	Request.bBendsSideways = bBendsSideways;
	Request.EndQuarterTurns = QuarterTurnsBetween(Direction, *EntryDirection);
	Request.LaneCount = Choices.GetWidth();
	Request.bCanLeaveVertically = Piece.SnapsToFoundationEdges();
	Request.UprightInset = FRounding::ToTenths(StartUprightInset());
	Request.MiddleLiftSteps = Choices.GetBridgeMiddleLift();
	Request.PieceSize = Piece.GetSize();
	if (!Request.IsWithinLimits())
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}
	UpdatePlan(Request);
}

double FSmoothBridgeSession::RoomAcross(const FAimedSupport& Support, const FVector& Across) const
{
	return FMath::Max(0.5 * (Support.SizeAlong(Across) - Piece.GetSize().ClampedWidth()), 0.0);
}

FVector FSmoothBridgeSession::SpotOn(const FAimedSupport& Support) const
{
	const FLevelDirections::FFourDirections Axes = Support.LevelAxes();
	FVector Spot = Support.GetLocation();
	for (const FVector& Axis : {Axes[0], Axes[2]})
	{
		Spot += Axis * Support.OffsetNearAimAlong(Axis, Piece.GetSize().ClampedWidth(), Piece.GetGridStep());
	}
	return Spot;
}

FTransform FSmoothBridgeSession::MarkerAt(const FAimedSupport& Support, const FVector& Spot) const
{
	const FTransform& Transform = Support.GetTransform();
	return FTransform(Transform.GetRotation(), Spot, Transform.GetScale3D() * 1.02);
}

TOptional<FSnappedEdge> FSmoothBridgeSession::SnappedEdgeOn(const FAimedSupport& Support) const
{
	const FPieceSize& Size = Piece.GetSize();
	return FSnappedEdge::On(Support, VanillaSnapThisFrame(), Size.ClampedWidth(), Piece.GetGridStep(), Size.ClampedThickness());
}

double FSmoothBridgeSession::StartUprightInset() const
{
	return PickedEdge ? PickedEdge->UprightInset : 0.5 * Piece.GetSize().ClampedThickness();
}

FTransform FSmoothBridgeSession::LeavingPieceAt(const FSupportEdge& Edge, const FVector& PathDirection, double UprightInset) const
{
	if (Piece.SnapsToFoundationEdges())
	{
		return FSupportEdgePiece::StandingUp(Edge, PathDirection, UprightInset, Piece.GetSize());
	}
	return FSupportEdgePiece::Lying(Edge, PathDirection, true, Piece.GetSize());
}

TOptional<FTransform> FSmoothBridgeSession::LeavingPieceOn(const TOptional<FSnappedEdge>& SnappedEdge) const
{
	if (!SnappedEdge)
	{
		return {};
	}
	return LeavingPieceAt(SnappedEdge->Edge, SnappedEdge->Outward, SnappedEdge->UprightInset);
}

FTransform FSmoothBridgeSession::ArrivingPieceAt(const FSupportEdge& Edge, const FVector& PathDirection) const
{
	return FSupportEdgePiece::Lying(Edge, PathDirection, false, Piece.GetSize());
}

bool FSmoothBridgeSession::SnapsToChosenEdge(const FAimedSupport& Support) const
{
	return Support.IsWall() || Piece.SnapsToFoundationEdges();
}

bool FSmoothBridgeSession::ShowsHologramAsStart() const
{
	return Step == ESessionStep::ChoosingStart && !IsBuildRequested() && AimedEdge.IsSet() && Piece.SnapsToFoundationEdges();
}

void FSmoothBridgeSession::AddMarker(const FAimedSupport& Support, const FVector& Spot, const TOptional<FTransform>& EdgePiece, TArray<FTransform>& OutWorldTransforms) const
{
	if (!SnapsToChosenEdge(Support))
	{
		OutWorldTransforms.Add(MarkerAt(Support, Spot));
		return;
	}
	if (Plan.Pieces.Num() > 0)
	{
		return;
	}
	if (EdgePiece)
	{
		OutWorldTransforms.Add(Piece.ToBuildable(*EdgePiece));
	}
}

void FSmoothBridgeSession::CollectPreview(TArray<FTransform>& OutWorldTransforms)
{
	if (ShowsHologramAsStart())
	{
		HiddenMeshes.Restore();
		return;
	}
	if (AFGBuildableHologram* Owner = GetHologram())
	{
		HiddenMeshes.Hide(*Owner);
	}

	if (Step == ESessionStep::ChoosingStart && !IsBuildRequested())
	{
		if (AimedSupport)
		{
			AddMarker(*AimedSupport, SpotOn(*AimedSupport), LeavingPieceOn(AimedEdge), OutWorldTransforms);
		}
		return;
	}

	if (PickedSupport)
	{
		AddMarker(*PickedSupport, SpotOn(*PickedSupport), StartEdgePiece ? StartEdgePiece : LeavingPieceOn(PickedEdge), OutWorldTransforms);
	}
	for (const FPlannedPiece& PlannedPiece : Plan.Pieces)
	{
		OutWorldTransforms.Add(Piece.ToBuildable(PlannedPiece));
	}
	if (!IsBuildRequested() && AimedSupport && Plan.Problem != EBuildProblem::BridgeEndNotAimed)
	{
		AddMarker(*AimedSupport, LandingSpot, EndEdgePiece, OutWorldTransforms);
	}
}

bool FSmoothBridgeSession::TryChooseStart()
{
	if (!CanPickAimedSupport())
	{
		return false;
	}
	const FAimedSupport Picked = *AimedSupport;
	const AFGBuildableHologram* Owner = GetHologram();
	const FVector Nudge = Owner && AimedEdge ? Owner->GetActorLocation() - StartPinnedLocation : FVector::ZeroVector;
	const TOptional<FSnappedEdge> PickedEdgeNow = AimedEdge ? AimedEdge->MovedBy(Nudge) : TOptional<FSnappedEdge>();
	ReturnToStart();
	PickedSupport = Picked;
	PickedEdge = PickedEdgeNow;
	ReleaseHologramLock();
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
		TEXT("Bridge: built %d pieces of %s (%d wide, %s, %.1f cm along, %.1f cm aside, %.1f cm down, %.2f to %.2f deg; %d/%d/%d, largest step %.3f deg, steepest %.3f deg, %.3f to %.3f long)"),
		Plan.Pieces.Num(), *BuildClassName(), Request.LaneCount, BendDescription,
		FVector::DotProduct(Between, Request.Direction()), FVector::DotProduct(Between, FLevelDirections::RightOf(Request.Direction())),
		-Between.Z, Request.Start.TiltDegrees, Request.End.TiltDegrees,
		Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.ShortestScale, Shape.LongestScale);
}
