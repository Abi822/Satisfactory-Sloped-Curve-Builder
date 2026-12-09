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

void FSmoothBridgeSession::AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const
{
	TPlannedBuildModeSession::AddKeyPanelRows(OutRows);
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	OutRows.Add(FKeyPanelRows::Placement(Choices.IsHorizontal(GetShape())));
	if (Piece.CanLieWidthAlongPath())
	{
		OutRows.Add(FKeyPanelRows::Side(Choices.IsOnItsSide(GetShape())));
	}
	OutRows.Add(FKeyPanelRows::Lanes(Choices.GetWidth(), false));
	OutRows.Add(FKeyPanelRows::BridgeBend(Choices.GetBridgeMiddleLift() * FBuildLimits::EndHeightStep));
}

bool FSmoothBridgeSession::LaysWidthAlongPath() const
{
	return FBuilderChoices::Local().IsOnItsSide(GetShape());
}

bool FSmoothBridgeSession::CanPickAimedSupport() const
{
	return AimedSupport && (!AimedSupport->IsRamp() || AimedSupport->IsAimedAtTop());
}

bool FSmoothBridgeSession::BuildsArch() const
{
	return !FBuilderChoices::Local().IsHorizontal(GetShape());
}

EBuildProblem FSmoothBridgeSession::EndNotAimedProblem() const
{
	return BuildsArch() ? EBuildProblem::ArchEndNotAimed : EBuildProblem::BridgeEndNotAimed;
}

bool FSmoothBridgeSession::IsEndAimed() const
{
	return Plan.Problem != EBuildProblem::BridgeEndNotAimed && Plan.Problem != EBuildProblem::ArchEndNotAimed;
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
		PinHologramAt(EdgePiece ? Piece.ToBuildable(*EdgePiece) : AimedSupport->GetTransform());
		return true;
	}

	if (!PickedSupport)
	{
		ResetPlan(EndNotAimedProblem());
		return false;
	}
	EndNudge = FVector::ZeroVector;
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
	const FVector NudgeNow = NudgeSincePinned();
	const bool bWasNudged = !NudgeNow.Equals(EndNudge, 0.01);
	EndNudge = NudgeNow;
	const bool bHadPlannedRequest = bHasPlannedRequest;
	const FBridgeRequest RequestBefore = PlannedRequest;
	UpdatePlanToAimedSupport();
	return bWasNudged || bHasPlannedRequest != bHadPlannedRequest || !(PlannedRequest == RequestBefore);
}

FBridgeEnd FSmoothBridgeSession::RoundedBridgeEnd(const FSupportEdge &Edge)
{
	FBridgeEnd End;
	End.TopEdge = FRounding::ToTenths(Edge.TopEdge);
	End.TiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.Tilt));
	End.FaceLeanDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Edge.FaceLean));
	return End;
}

TOptional<FVector> FSmoothBridgeSession::EntryDirectionInto(const FAimedSupport &EndSupport, const FVector &Direction, const FVector &StartEdge)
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

int32 FSmoothBridgeSession::QuarterTurnsBetween(const FVector &Direction, const FVector &EntryDirection)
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
	LeavingEdge.Reset();
	EndEdgePiece.Reset();
	if (!AimedSupport || AimedSupport->GetLocation().Equals(PickedSupport->GetLocation(), 1.0))
	{
		ResetPlan(EndNotAimedProblem());
		return;
	}
	if (BuildsArch())
	{
		UpdateArchPlanToAimedSupport();
		return;
	}

	const FVector ToEnd = AimedSupport->GetLocation() - PickedSupport->GetLocation();
	const FLevelDirections::FFourDirections Directions = PickedSupport->LeavingDirections();
	const FVector Direction = PickedEdge ? PickedEdge->Outward : Directions[FLevelDirections::IndexOfMostAligned(Directions, ToEnd)];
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
	const FVector StartShift = PickedEdge
								   ? PickedEdge->Edge.TopEdge - StartEdge->TopEdge
								   : StartRight * SidewaysOffsetFittingBoth(StartRight, EndRight);
	const double SidewaysShift = FVector::DotProduct(StartShift, StartRight);
	const FSnappedEdge Leaving = PickedEdge
									 ? *PickedEdge
									 : FSnappedEdge{Direction, *StartEdge, 0.5 * Piece.GetSize().ClampedThickness()}.MovedBy(StartShift);
	EndEdge->TopEdge += EndRight * SidewaysShift + FVector::UpVector * StartShift.Z + EndNudge;
	LeavingEdge = Leaving;
	EndEdgePiece = FSupportEdgePiece::Lying(*EndEdge, *EntryDirection, false, Piece.GetSize());

	FBuilderChoices &Choices = FBuilderChoices::Local();
	Choices.LimitBridgeMiddleLift(FMath::CeilToInt(FVector::Dist(Leaving.Edge.TopEdge, EndEdge->TopEdge) / FBuildLimits::EndHeightStep));

	FBridgeRequest Request;
	Request.YawDegrees = FLevelDirections::YawOf(Direction);
	Request.Start = RoundedBridgeEnd(Leaving.Edge);
	Request.End = RoundedBridgeEnd(*EndEdge);
	Request.bBendsSideways = bBendsSideways;
	Request.EndQuarterTurns = QuarterTurnsBetween(Direction, *EntryDirection);
	Request.LaneCount = Choices.GetWidth();
	Request.bCanLeaveVertically = Piece.SnapsToFoundationEdges();
	Request.UprightInset = FRounding::ToTenths(Leaving.UprightInset);
	Request.MiddleLiftSteps = Choices.GetBridgeMiddleLift();
	Request.PieceSize = Piece.GetSize();
	if (!Request.IsWithinLimits())
	{
		ResetPlan(EBuildProblem::BridgeEndNotAimed);
		return;
	}
	UpdatePlan(Request);
}

void FSmoothBridgeSession::UpdateArchPlanToAimedSupport()
{
	const FVector ToEnd = AimedSupport->GetLocation() - PickedSupport->GetLocation();
	const FLevelDirections::FFourDirections Directions = PickedSupport->LeavingDirections();
	const FVector Outward = PickedEdge ? PickedEdge->Outward : Directions[FLevelDirections::IndexOfMostAligned(Directions, ToEnd)];
	const TOptional<FSupportEdge> StartEdge = Outward.IsNearlyZero() ? TOptional<FSupportEdge>() : PickedSupport->EdgeFacing(Outward, true);
	if (!StartEdge)
	{
		ResetPlan(EBuildProblem::ArchEndNotAimed);
		return;
	}

	const FPieceSize &Size = Piece.GetSize();
	const FSnappedEdge Leaving = PickedEdge ? *PickedEdge : FSnappedEdge{Outward, *StartEdge, 0.5 * Size.ClampedThickness()};
	const FVector StartFoot = Leaving.Edge.TopEdge - Leaving.Outward * Leaving.UprightInset;
	const FVector ArchDirection = FVector::DotProduct(AimedSupport->GetLocation() - StartFoot, Outward) >= 0.0 ? Outward : -Outward;
	TOptional<FSupportEdge> EndEdge = AimedSupport->EdgeFacing(ArchDirection, false);
	if (!EndEdge)
	{
		ResetPlan(EBuildProblem::ArchEndNotAimed);
		return;
	}

	const FVector Across = FLevelDirections::RightOf(ArchDirection);
	const double StartLift = Leaving.Edge.TopEdge.Z - StartEdge->TopEdge.Z;
	FVector EndFoot = EndEdge->TopEdge + ArchDirection * Leaving.UprightInset;
	EndFoot += Across * FVector::DotProduct(StartFoot - EndFoot, Across) + ArchDirection * FVector::DotProduct(EndNudge, ArchDirection) + FVector::UpVector * (StartLift + EndNudge.Z);
	EndEdge->TopEdge = EndFoot;
	LeavingEdge = Leaving;
	EndEdgePiece = FSupportEdgePiece::StandingUp(FSnappedEdge{-ArchDirection, *EndEdge, 0.0}, Size);

	FBuilderChoices &Choices = FBuilderChoices::Local();
	Choices.LimitBridgeMiddleLift(FMath::CeilToInt(0.5 * FBuildLimits::MaxLengthInPieces * Size.ClampedLength() / FBuildLimits::EndHeightStep));

	const FVector HalfThickness = ArchDirection * (0.5 * Size.ClampedThickness());
	FBridgeRequest Request;
	Request.YawDegrees = FLevelDirections::YawOf(ArchDirection);
	Request.Start.TopEdge = FRounding::ToTenths(StartFoot - HalfThickness);
	Request.End.TopEdge = FRounding::ToTenths(EndFoot + HalfThickness);
	Request.bArches = true;
	Request.LaneCount = Choices.GetWidth();
	Request.MiddleLiftSteps = Choices.GetBridgeMiddleLift();
	Request.PieceSize = Size;
	if (!Request.IsWithinLimits())
	{
		ResetPlan(EBuildProblem::ArchEndNotAimed);
		return;
	}
	UpdatePlan(Request);
}

double FSmoothBridgeSession::RoomAcross(const FAimedSupport &Support, const FVector &Across) const
{
	return FMath::Max(0.5 * (Support.SizeAlong(Across) - Piece.GetSize().ClampedWidth()), 0.0);
}

double FSmoothBridgeSession::SidewaysOffsetFittingBoth(const FVector &StartRight, const FVector &EndRight) const
{
	const double Room = FMath::Min(RoomAcross(*PickedSupport, StartRight), RoomAcross(*AimedSupport, EndRight));
	return FMath::Clamp(FVector::DotProduct(SpotOn(*PickedSupport) - PickedSupport->GetLocation(), StartRight), -Room, Room);
}

FVector FSmoothBridgeSession::SpotOn(const FAimedSupport &Support) const
{
	const FLevelDirections::FFourDirections Axes = Support.LevelAxes();
	FVector Spot = Support.GetLocation();
	for (const FVector &Axis : {Axes[0], Axes[2]})
	{
		Spot += Axis * Support.OffsetNearAimAlong(Axis, Piece.GetSize().ClampedWidth(), Piece.GetGridStep());
	}
	return Spot;
}

FTransform FSmoothBridgeSession::MarkerOn(const FAimedSupport &Support) const
{
	return Piece.FillingBox(Support.GetBlock(), Support.GetBlockSize() * 1.02);
}

TOptional<FSnappedEdge> FSmoothBridgeSession::SnappedEdgeOn(const FAimedSupport &Support) const
{
	return FSnappedEdge::On(Support, VanillaSnapThisFrame(), Piece.GetSize().ClampedWidth(), Piece);
}

TOptional<FTransform> FSmoothBridgeSession::LeavingPieceOn(const TOptional<FSnappedEdge> &Edge) const
{
	if (!Edge)
	{
		return {};
	}
	if (Piece.SnapsToFoundationEdges() || BuildsArch())
	{
		return FSupportEdgePiece::StandingUp(*Edge, Piece.GetSize());
	}
	return FSupportEdgePiece::Lying(Edge->Edge, Edge->Outward, true, Piece.GetSize());
}

bool FSmoothBridgeSession::SnapsToChosenEdge(const FAimedSupport &Support) const
{
	return Support.IsWall() || Piece.SnapsToFoundationEdges() || BuildsArch();
}

bool FSmoothBridgeSession::ShowsHologramAsStart() const
{
	return Step == ESessionStep::ChoosingStart && !IsBuildRequested() && AimedEdge.IsSet();
}

void FSmoothBridgeSession::AddMarker(const FAimedSupport &Support, const TOptional<FTransform> &EdgePiece, TArray<FTransform> &OutWorldTransforms) const
{
	if (!SnapsToChosenEdge(Support))
	{
		OutWorldTransforms.Add(MarkerOn(Support));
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

void FSmoothBridgeSession::CollectPreview(TArray<FTransform> &OutWorldTransforms)
{
	if (ShowsHologramAsStart())
	{
		HiddenMeshes.Restore();
		return;
	}
	if (AFGBuildableHologram *Owner = GetHologram())
	{
		HiddenMeshes.Hide(*Owner);
	}

	if (Step == ESessionStep::ChoosingStart && !IsBuildRequested())
	{
		if (AimedSupport)
		{
			AddMarker(*AimedSupport, {}, OutWorldTransforms);
		}
		return;
	}

	if (PickedSupport)
	{
		AddMarker(*PickedSupport, LeavingPieceOn(LeavingEdge ? LeavingEdge : PickedEdge), OutWorldTransforms);
	}
	for (const FPlannedPiece &PlannedPiece : Plan.Pieces)
	{
		OutWorldTransforms.Add(Piece.ToBuildable(PlannedPiece));
	}
	if (!IsBuildRequested() && AimedSupport && IsEndAimed())
	{
		AddMarker(*AimedSupport, EndEdgePiece, OutWorldTransforms);
	}
}

bool FSmoothBridgeSession::TryChooseStart()
{
	if (!CanPickAimedSupport())
	{
		return false;
	}
	const FAimedSupport Picked = *AimedSupport;
	const TOptional<FSnappedEdge> NudgedEdge = AimedEdge ? AimedEdge->MovedBy(NudgeSincePinned()) : TOptional<FSnappedEdge>();
	ReturnToStart();
	PickedSupport = Picked;
	PickedEdge = NudgedEdge;
	LeavingEdge.Reset();
	EndEdgePiece.Reset();
	EndNudge = FVector::ZeroVector;
	ReleaseHologramLock();
	return true;
}

void FSmoothBridgeSession::ApplyPlacementMessages()
{
	AFGBuildableHologram *Owner = GetHologram();
	if (!Owner)
	{
		return;
	}

	TArray<TSubclassOf<UFGConstructDisqualifier>> GameProblems;
	Owner->GetConstructDisqualifiers(GameProblems);
	Owner->ResetConstructDisqualifiers();

	bool bHasProblem = false;
	for (const TSubclassOf<UFGConstructDisqualifier> &GameProblem : GameProblems)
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
	const FShapeSummary &Shape = Plan.Summary;
	const FBridgeRequest &Request = PlannedRequest;
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	const TCHAR *BendDescription = Request.bArches				  ? TEXT("an arch")
								   : !Request.bBendsSideways	  ? TEXT("straight")
								   : Request.EndQuarterTurns != 0 ? TEXT("turns a corner")
																  : TEXT("shifts sideways");
	return FString::Printf(
		TEXT("Bridge: built %d pieces of %s (%d wide, %s, %.1f cm along, %.1f cm aside, %.1f cm down, %.2f to %.2f deg; %d/%d/%d, largest step %.3f deg, steepest %.3f deg, %.3f to %.3f long)"),
		Plan.Pieces.Num(), *BuildClassName(), Request.LaneCount, BendDescription,
		FVector::DotProduct(Between, Request.Direction()), FVector::DotProduct(Between, FLevelDirections::RightOf(Request.Direction())),
		-Between.Z, Request.Start.TiltDegrees, Request.End.TiltDegrees,
		Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.ShortestScale, Shape.LongestScale);
}
