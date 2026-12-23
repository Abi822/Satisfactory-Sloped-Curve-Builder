#include "Sessions/SmoothBridgeSession.h"
#include "BuildGun/PlacementProblems.h"
#include "Choices/BuilderChoices.h"
#include "Geometry/Common/BuildLimits.h"
#include "Geometry/Common/LevelDirections.h"
#include "Geometry/Common/Rounding.h"
#include "Hologram/FGBuildableHologram.h"
#include "KeyPanel/KeyPanelRows.h"
#include "Pieces/SupportEdgePiece.h"

namespace BridgeSessionLimits
{
	constexpr double SamePlaceTolerance = 1.0;
	constexpr double SmallestAlignment = 0.999;
	constexpr double MarkerScale = 1.02;
}

void FSmoothBridgeSession::AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const
{
	TPlannedBuildModeSession::AddKeyPanelRows(OutRows);
	AddPlacementRows(OutRows);
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	OutRows.Add(FKeyPanelRows::Lanes(Choices.GetWidth(), false));
	OutRows.Add(FKeyPanelRows::BridgeBend(Choices.GetBridgeMiddleLift() * FBuildLimits::EndHeightStep));
}

bool FSmoothBridgeSession::WantsWidthAlongPath() const
{
	return FBuilderChoices::Local().IsOnItsSide(GetShape());
}

bool FSmoothBridgeSession::CanPickAimedSupport() const
{
	return AimedSupport && AimedSupport->CanStandOnTop();
}

bool FSmoothBridgeSession::BuildsArch() const
{
	return !FBuilderChoices::Local().IsHorizontal(GetShape());
}

EBuildProblem FSmoothBridgeSession::EndNotAimedProblem() const
{
	return BuildsArch() ? EBuildProblem::ArchEndNotAimed : EBuildProblem::BridgeEndNotAimed;
}

bool FSmoothBridgeSession::PinHologramForCurrentStep()
{
	if (!IsHeldInPlace())
	{
		AimedSupport = FAimedSupport::FromHit(LastHit);
	}
	return Step == ESessionStep::ChoosingStart ? PinAtAimedSupport() : PinAtPickedSupport();
}

bool FSmoothBridgeSession::PinAtAimedSupport()
{
	AimedEdge.Reset();
	ResetPlan(CanPickAimedSupport() ? EBuildProblem::None : EBuildProblem::BridgeStartNotAimed);
	if (!AimedSupport)
	{
		return false;
	}
	if (SnapsToChosenEdge(*AimedSupport))
	{
		AimedEdge = FSnappedEdge::On(*AimedSupport, VanillaSnapThisFrame(), Piece.GetSize().ClampedWidth(), Piece);
	}
	PinHologramAt(AimedEdge ? Piece.ToBuildable(LeavingPieceOn(*AimedEdge)) : AimedSupport->GetTransform());
	return true;
}

bool FSmoothBridgeSession::PinAtPickedSupport()
{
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
	const bool bHadPlannedRequest = bHasPlannedRequest;
	const FBridgeRequest RequestBefore = PlannedRequest;
	const bool bWasNudged = FollowEndNudge();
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
	const FVector EntryDirection = -EndSupport.LeavingDirectionToward(StartEdge);
	const bool bEntersStraight = FVector::DotProduct(EntryDirection, Direction) > BridgeSessionLimits::SmallestAlignment;
	const bool bEntersAcross = FMath::Abs(FVector::DotProduct(EntryDirection, FLevelDirections::RightOf(Direction))) > BridgeSessionLimits::SmallestAlignment;
	if (!bEntersStraight && !bEntersAcross)
	{
		return {};
	}
	return EntryDirection;
}

void FSmoothBridgeSession::UpdatePlanToAimedSupport()
{
	LeavingEdge.Reset();
	EndEdgePiece.Reset();
	const TOptional<FBridgeRequest> Request = RequestTowardsAim();
	if (!Request || !Request->IsWithinLimits())
	{
		ResetPlan(EndNotAimedProblem());
		return;
	}
	UpdatePlan(*Request);
}

TOptional<FBridgeRequest> FSmoothBridgeSession::RequestTowardsAim()
{
	if (!AimedSupport || AimedSupport->GetLocation().Equals(PickedSupport->GetLocation(), BridgeSessionLimits::SamePlaceTolerance))
	{
		return {};
	}
	const FVector Outward = PickedEdge ? PickedEdge->Outward : PickedSupport->LeavingDirectionToward(AimedSupport->GetLocation());
	const TOptional<FSupportEdge> StartEdge = PickedSupport->EdgeLeaving(Outward);
	if (!StartEdge)
	{
		return {};
	}
	const FSnappedEdge MiddleOfEdge{Outward, *StartEdge, 0.5 * Piece.GetSize().ClampedThickness()};
	return BuildsArch() ? RequestArchFrom(MiddleOfEdge) : RequestAcrossGapFrom(MiddleOfEdge);
}

TOptional<FBridgeRequest> FSmoothBridgeSession::RequestAcrossGapFrom(const FSnappedEdge &MiddleOfEdge)
{
	const FVector &Direction = MiddleOfEdge.Outward;
	const FVector &StartEdge = MiddleOfEdge.Edge.TopEdge;
	const FVector StartRight = FLevelDirections::RightOf(Direction);
	const double EndOffAxis = FVector::DotProduct(AimedSupport->GetLocation() - PickedSupport->GetLocation(), StartRight);
	const bool bBendsSideways = FMath::Abs(EndOffAxis) > FBuildLimits::BridgeInLineTolerance;
	const TOptional<FVector> EntryDirection = bBendsSideways ? EntryDirectionInto(*AimedSupport, Direction, StartEdge) : Direction;
	if (!EntryDirection)
	{
		return {};
	}
	TOptional<FSupportEdge> EndEdge = AimedSupport->EdgeEntering(*EntryDirection);
	if (!EndEdge)
	{
		return {};
	}

	const FVector EndRight = FLevelDirections::RightOf(*EntryDirection);
	LeavingEdge = PickedEdge ? *PickedEdge : MiddleOfEdge.MovedBy(StartRight * SidewaysOffsetFittingBoth(StartRight, EndRight));
	const FVector StartShift = LeavingEdge->Edge.TopEdge - StartEdge;
	EndEdge->TopEdge += EndRight * FVector::DotProduct(StartShift, StartRight) + FVector::UpVector * StartShift.Z + EndNudge;
	EndEdgePiece = FSupportEdgePiece::LyingBehind(*EndEdge, *EntryDirection, Piece.GetSize());

	FBridgeRequest Request = RequestAlong(Direction, FVector::Dist(LeavingEdge->Edge.TopEdge, EndEdge->TopEdge));
	Request.Start = RoundedBridgeEnd(LeavingEdge->Edge);
	Request.End = RoundedBridgeEnd(*EndEdge);
	Request.bBendsSideways = bBendsSideways;
	Request.EndQuarterTurns = FMath::RoundToInt32(FVector::DotProduct(*EntryDirection, StartRight));
	Request.bCanLeaveVertically = Piece.IsWall();
	Request.UprightInset = FRounding::ToTenths(LeavingEdge->UprightInset);
	return Request;
}

TOptional<FBridgeRequest> FSmoothBridgeSession::RequestArchFrom(const FSnappedEdge &MiddleOfEdge)
{
	const FSnappedEdge Leaving = PickedEdge ? *PickedEdge : MiddleOfEdge;
	const FVector StartFoot = Leaving.Edge.TopEdge - Leaving.Outward * Leaving.UprightInset;
	const bool bEndIsAhead = FVector::DotProduct(AimedSupport->GetLocation() - StartFoot, Leaving.Outward) >= 0.0;
	const FVector Direction = bEndIsAhead ? Leaving.Outward : -Leaving.Outward;
	TOptional<FSupportEdge> EndEdge = AimedSupport->EdgeEntering(Direction);
	if (!EndEdge)
	{
		return {};
	}

	const FVector Right = FLevelDirections::RightOf(Direction);
	const double StartLift = Leaving.Edge.TopEdge.Z - MiddleOfEdge.Edge.TopEdge.Z;
	FVector EndFoot = EndEdge->TopEdge + Direction * Leaving.UprightInset;
	EndFoot += Right * FVector::DotProduct(StartFoot - EndFoot, Right);
	EndFoot += Direction * FVector::DotProduct(EndNudge, Direction);
	EndFoot += FVector::UpVector * (StartLift + EndNudge.Z);
	EndEdge->TopEdge = EndFoot;

	const FPieceSize &Size = Piece.GetSize();
	LeavingEdge = Leaving;
	EndEdgePiece = FSupportEdgePiece::StandingUp(FSnappedEdge{-Direction, *EndEdge, 0.0}, Size);

	const FVector HalfThickness = Direction * (0.5 * Size.ClampedThickness());
	FBridgeRequest Request = RequestAlong(Direction, 0.5 * FBuildLimits::MaxLengthInPieces * Size.ClampedLength());
	Request.Start.TopEdge = FRounding::ToTenths(StartFoot - HalfThickness);
	Request.End.TopEdge = FRounding::ToTenths(EndFoot + HalfThickness);
	Request.bArches = true;
	return Request;
}

FBridgeRequest FSmoothBridgeSession::RequestAlong(const FVector &Direction, double LargestMiddleLift) const
{
	FBuilderChoices &Choices = FBuilderChoices::Local();
	Choices.LimitBridgeMiddleLift(FMath::CeilToInt(LargestMiddleLift / FBuildLimits::EndHeightStep));

	FBridgeRequest Request;
	Request.YawDegrees = FLevelDirections::YawOf(Direction);
	Request.LaneCount = Choices.GetWidth();
	Request.MiddleLiftSteps = Choices.GetBridgeMiddleLift();
	Request.PieceSize = Piece.GetSize();
	return Request;
}

double FSmoothBridgeSession::SidewaysOffsetFittingBoth(const FVector &StartRight, const FVector &EndRight) const
{
	const double PieceWidth = Piece.GetSize().ClampedWidth();
	const double Room = FMath::Min(PickedSupport->RoomAlong(StartRight, PieceWidth), AimedSupport->RoomAlong(EndRight, PieceWidth));
	const FVector PickedOffset = PickedSupport->OffsetNearAim(PieceWidth, Piece.GetGridStep());
	return FMath::Clamp(FVector::DotProduct(PickedOffset, StartRight), -Room, Room);
}

FTransform FSmoothBridgeSession::LeavingPieceOn(const FSnappedEdge &Edge) const
{
	if (Piece.IsWall() || BuildsArch())
	{
		return FSupportEdgePiece::StandingUp(Edge, Piece.GetSize());
	}
	return FSupportEdgePiece::LyingAhead(Edge.Edge, Edge.Outward, Piece.GetSize());
}

bool FSmoothBridgeSession::SnapsToChosenEdge(const FAimedSupport &Support) const
{
	return Support.IsWall() || Piece.IsWall() || BuildsArch();
}

void FSmoothBridgeSession::AddMarker(const FAimedSupport &Support, const TOptional<FTransform> &EdgePiece, TArray<FTransform> &OutWorldTransforms) const
{
	if (!SnapsToChosenEdge(Support))
	{
		OutWorldTransforms.Add(Piece.FillingBox(Support.GetBlock(), Support.GetBlockSize() * BridgeSessionLimits::MarkerScale));
	}
	else if (EdgePiece && Plan.Pieces.IsEmpty())
	{
		OutWorldTransforms.Add(Piece.ToBuildable(*EdgePiece));
	}
}

void FSmoothBridgeSession::CollectPreview(TArray<FTransform> &OutWorldTransforms)
{
	const bool bHologramIsStart = IsChoosingStart() && AimedEdge;
	if (bHologramIsStart)
	{
		ShowHologram();
		return;
	}
	HideHologram();
	if (IsChoosingStart())
	{
		if (AimedSupport)
		{
			AddMarker(*AimedSupport, {}, OutWorldTransforms);
		}
		return;
	}

	if (PickedSupport)
	{
		const TOptional<FSnappedEdge> &Edge = LeavingEdge ? LeavingEdge : PickedEdge;
		AddMarker(*PickedSupport, Edge ? LeavingPieceOn(*Edge) : TOptional<FTransform>(), OutWorldTransforms);
	}
	AddPlannedPieces(OutWorldTransforms);
	if (AimedSupport && !IsBuildRequested() && Plan.Problem != EndNotAimedProblem())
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
	PickedSupport = AimedSupport;
	PickedEdge.Reset();
	if (AimedEdge)
	{
		PickedEdge = AimedEdge->MovedBy(NudgeSincePinned());
	}
	LeavingEdge.Reset();
	EndEdgePiece.Reset();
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

const TCHAR *FSmoothBridgeSession::DescribeBend(const FBridgeRequest &Request)
{
	if (Request.bArches)
	{
		return TEXT("an arch");
	}
	if (!Request.bBendsSideways)
	{
		return TEXT("straight");
	}
	return Request.EndQuarterTurns != 0 ? TEXT("turns a corner") : TEXT("shifts sideways");
}

FString FSmoothBridgeSession::DescribeBuild() const
{
	const FShapeSummary &Shape = Plan.Summary;
	const FBridgeRequest &Request = PlannedRequest;
	const FVector Between = Request.End.TopEdge - Request.Start.TopEdge;
	return FString::Printf(
		TEXT("Bridge: built %d pieces of %s (%d wide, %s, %.1f cm along, %.1f cm aside, %.1f cm down, %.2f to %.2f deg; %d/%d/%d, largest step %.3f deg, steepest %.3f deg, %.3f to %.3f long)"),
		Plan.Pieces.Num(), *BuildClassName(), Request.LaneCount, DescribeBend(Request),
		FVector::DotProduct(Between, Request.Direction()), FVector::DotProduct(Between, FLevelDirections::RightOf(Request.Direction())),
		-Between.Z, Request.Start.TiltDegrees, Request.End.TiltDegrees,
		Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.ShortestScale, Shape.LongestScale);
}
