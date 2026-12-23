#include "Sessions/BuildModeSession.h"
#include "Buildables/FGBuildable.h"
#include "Choices/BuilderChoices.h"
#include "Choices/BuilderKeys.h"
#include "Engine/World.h"
#include "Hologram/FGBuildableHologram.h"
#include "KeyPanel/KeyPanelRows.h"
#include "Preview/HologramPreview.h"
#include "Sessions/LocalBuilder.h"
#include "Sessions/SessionRegistry.h"
#include "SlopedCurveBuilderModule.h"
#include "TimerManager.h"

namespace BuildModeSessionTiming
{
	constexpr float ClientReturnSeconds = 1.f;
}

FBuildModeSession::FBuildModeSession(AFGBuildableHologram &InHologram, const FSessionCarryOver &CarryOver)
	: Piece(FBuildPiece::BuiltBy(&InHologram).Get(FBuildPiece())), EndHeightSteps(CarryOver.EndHeightSteps), PieceAsBuilt(Piece), Hologram(&InHologram)
{
}

void FBuildModeSession::TurnPiece(bool bWidthAlongPath)
{
	Piece = PieceAsBuilt.Turned(bWidthAlongPath);
}

FSessionCarryOver FBuildModeSession::CarryOver() const
{
	return FSessionCarryOver{EndHeightSteps};
}

void FBuildModeSession::AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const
{
	OutRows.Add(FKeyPanelRows::Shape(GetShape()));
}

void FBuildModeSession::AddPlacementRows(TArray<FKeyPanelRow> &OutRows) const
{
	const FBuilderChoices &Choices = FBuilderChoices::Local();
	OutRows.Add(FKeyPanelRows::Placement(Choices.IsHorizontal(GetShape())));
	if (Piece.IsWall())
	{
		OutRows.Add(FKeyPanelRows::Side(Choices.IsOnItsSide(GetShape())));
	}
}

bool FBuildModeSession::IsOwnedBy(const AFGHologram *Candidate) const
{
	return Candidate && Hologram.Get() == Candidate;
}

FString FBuildModeSession::BuildClassName() const
{
	const AFGBuildableHologram *Owner = GetHologram();
	return GetNameSafe(Owner ? Owner->GetBuildClass() : nullptr);
}

bool FBuildModeSession::IsChoosingStart() const
{
	return Step == ESessionStep::ChoosingStart && !bBuildRequested;
}

bool FBuildModeSession::IsChoosingEnd() const
{
	return Step == ESessionStep::ChoosingEnd && !bBuildRequested;
}

bool FBuildModeSession::ShowsWholePlan() const
{
	return bReceivedFromClient || !IsChoosingStart();
}

bool FBuildModeSession::IsHeldInPlace() const
{
	const AFGBuildableHologram *Owner = GetHologram();
	return Owner && Owner->IsHologramLocked() && IsChoosingEnd();
}

void FBuildModeSession::ReleaseHologramLock()
{
	AFGBuildableHologram *Owner = GetHologram();
	if (Owner && Owner->IsHologramLocked())
	{
		Owner->LockHologramPosition(false);
	}
}

void FBuildModeSession::PinHologramAt(const FTransform &Transform)
{
	PinnedRotation = Transform.GetRotation();
	PinnedLocation = Transform.GetLocation();
	if (AFGBuildableHologram *Owner = GetHologram())
	{
		Owner->SetActorLocationAndRotation(Transform.GetLocation(), Transform.GetRotation());
	}
}

FVector FBuildModeSession::NudgeSincePinned() const
{
	const AFGBuildableHologram *Owner = GetHologram();
	return Owner ? Owner->GetActorLocation() - PinnedLocation : FVector::ZeroVector;
}

bool FBuildModeSession::FollowEndNudge()
{
	const FVector Nudge = NudgeSincePinned();
	const bool bWasNudged = !Nudge.Equals(EndNudge, 0.01);
	EndNudge = Nudge;
	return bWasNudged;
}

void FBuildModeSession::KeepPinnedRotation() const
{
	AFGBuildableHologram *Owner = GetHologram();
	if (Owner && PinnedRotation && !Owner->GetActorQuat().Equals(*PinnedRotation, UE_KINDA_SMALL_NUMBER))
	{
		Owner->SetActorRotation(*PinnedRotation);
	}
}

void FBuildModeSession::ResetPlan(EBuildProblem Problem)
{
	Plan = FBuildPlan::Failed(Problem);
	bHasPlannedRequest = false;
}

void FBuildModeSession::ReturnToStart()
{
	Step = ESessionStep::ChoosingStart;
	bBuildRequested = false;
	LastPlacementFrame = 0;
	ResetPlan(EBuildProblem::None);
}

void FBuildModeSession::RememberAim(const FHitResult &Hit)
{
	if (IsHeldInPlace())
	{
		return;
	}
	LastHit = Hit;
	AimPoint = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : FVector(Hit.TraceEnd);
}

bool FBuildModeSession::WantsVanillaSnap() const
{
	return LastPlacementFrame != GFrameCounter && IsChoosingStart() && Piece.IsWall();
}

void FBuildModeSession::RememberVanillaSnap(bool bSnapped, const FTransform &SnappedTransform)
{
	VanillaSnap = SnappedTransform;
	VanillaSnapFrame = bSnapped ? GFrameCounter : 0;
}

TOptional<FTransform> FBuildModeSession::VanillaSnapThisFrame() const
{
	if (VanillaSnapFrame != GFrameCounter)
	{
		return {};
	}
	return VanillaSnap;
}

bool FBuildModeSession::PlaceHologram(const FHitResult &Hit)
{
	if (LastPlacementFrame == GFrameCounter)
	{
		return bPinnedThisFrame;
	}
	LastPlacementFrame = GFrameCounter;
	RememberAim(Hit);
	if (!bBuildRequested)
	{
		TurnPiece(WantsWidthAlongPath());
	}
	bPinnedThisFrame = bBuildRequested || PinHologramForCurrentStep();
	return bPinnedThisFrame;
}

void FBuildModeSession::RefreshPreview(const FHitResult &Hit)
{
	if (LastPlacementFrame != GFrameCounter)
	{
		RememberAim(Hit);
	}
	ShowPreview();
}

void FBuildModeSession::ShowPreview()
{
	AFGBuildableHologram *Owner = GetHologram();
	if (!Owner)
	{
		return;
	}
	TArray<FTransform> WorldTransforms;
	CollectPreview(WorldTransforms);
	FHologramPreview::Show(*Owner, WorldTransforms);
}

void FBuildModeSession::HideHologram()
{
	if (AFGBuildableHologram *Owner = GetHologram())
	{
		HiddenMeshes.Hide(*Owner);
	}
}

void FBuildModeSession::ShowHologram()
{
	HiddenMeshes.Restore();
}

void FBuildModeSession::AddPlannedPieces(TArray<FTransform> &OutWorldTransforms) const
{
	for (const FPlannedPiece &PlannedPiece : Plan.Pieces)
	{
		OutWorldTransforms.Add(Piece.ToBuildable(PlannedPiece));
	}
}

bool FBuildModeSession::HandlePrimaryClick()
{
	if (bBuildRequested)
	{
		return false;
	}
	if (Step == ESessionStep::ChoosingStart)
	{
		if (TryChooseStart())
		{
			StartChoosingEnd();
		}
		return false;
	}
	AFGBuildableHologram *Owner = GetHologram();
	if (!Owner || !Plan.CanBuild() || !Owner->CanConstruct())
	{
		return false;
	}
	bBuildRequested = true;
	ScheduleReturnToStart();
	return true;
}

void FBuildModeSession::StartChoosingEnd()
{
	ReturnToStart();
	EndNudge = FVector::ZeroVector;
	ReleaseHologramLock();
	Step = ESessionStep::ChoosingEnd;
}

bool FBuildModeSession::HandleSecondaryClick()
{
	if (!IsChoosingEnd())
	{
		return false;
	}
	ReturnToStart();
	return true;
}

bool FBuildModeSession::HandleScroll(int32 Delta)
{
	if (bBuildRequested || Delta == 0)
	{
		return false;
	}
	const AFGBuildableHologram *Owner = GetHologram();
	const APlayerController *Controller = Owner ? FLocalBuilder::ControllerOf(*Owner) : nullptr;
	if (FBuilderChoices::HasBend(GetShape()) && Controller && FBuilderKeys::IsBendKeyHeld(*Controller))
	{
		return true;
	}
	if (Step != ESessionStep::ChoosingEnd)
	{
		return false;
	}
	ScrollWhileChoosingEnd(Delta);
	FollowWhileHeld();
	return true;
}

int32 FBuildModeSession::GetCostMultiplier()
{
	PlanReceivedRequestOnce();
	return ShowsWholePlan() ? Plan.Pieces.Num() : PiecesBeforeStartIsChosen();
}

void FBuildModeSession::UpdatePlacementMessages()
{
	PlanReceivedRequestOnce();
	FollowWhileHeld();
	ApplyPlacementMessages();
}

void FBuildModeSession::FollowWhileHeld()
{
	if (!IsHeldInPlace())
	{
		return;
	}
	KeepPinnedRotation();
	if (FollowLockedHologram())
	{
		ShowPreview();
	}
}

AActor *FBuildModeSession::Construct(TArray<AActor *> &OutChildren, FNetConstructionID ConstructionId)
{
	PlanReceivedRequestOnce();
	AFGBuildableHologram *Owner = GetHologram();
	if (!Owner || !Plan.CanBuild())
	{
		return nullptr;
	}

	const FTransform HologramTransform = Owner->GetActorTransform();
	AActor *FirstBuilt = nullptr;
	int32 InstanceCounter = 0;
	for (const FPlannedPiece &PlannedPiece : Plan.Pieces)
	{
		const FTransform RelativeTransform = Piece.ToBuildable(PlannedPiece).GetRelativeTransform(HologramTransform);
		AFGBuildable *Built = Owner->ConstructInstance(RelativeTransform, OutChildren, ConstructionId, InstanceCounter++);
		if (!FirstBuilt)
		{
			FirstBuilt = Built;
		}
	}
	UE_LOG(LogSlopedCurveBuilder, Log, TEXT("%s"), *DescribeBuild());
	return FirstBuilt;
}

void FBuildModeSession::AcceptReceivedRequest(FArchive &Archive)
{
	SerializeRequest(Archive);
	bReceivedFromClient = true;
	bBuildRequested = true;
	if (Archive.IsError() || !IsRequestWithinLimits())
	{
		ResetPlan(EBuildProblem::RequestNotValid);
		bReceivedRequestPlanned = true;
	}
}

void FBuildModeSession::PlanReceivedRequestOnce()
{
	if (!bReceivedFromClient || bReceivedRequestPlanned)
	{
		return;
	}
	bReceivedRequestPlanned = true;
	Plan = PlanRequest();
	bHasPlannedRequest = true;
}

void FBuildModeSession::End()
{
	ShowHologram();
	if (AFGBuildableHologram *Owner = GetHologram())
	{
		FHologramPreview::Clear(*Owner);
	}
}

void FBuildModeSession::ScheduleReturnToStart()
{
	AFGBuildableHologram *Owner = GetHologram();
	UWorld *World = Owner ? Owner->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const FTimerDelegate ReturnToStartLater = FTimerDelegate::CreateStatic(&FBuildModeSession::ReturnPlayerSessionToStart, Hologram);
	if (World->GetNetMode() == NM_Client)
	{
		World->GetTimerManager().SetTimer(ReturnToStartTimer, ReturnToStartLater, BuildModeSessionTiming::ClientReturnSeconds, false);
	}
	else
	{
		World->GetTimerManager().SetTimerForNextTick(ReturnToStartLater);
	}
}

void FBuildModeSession::ReturnPlayerSessionToStart(TWeakObjectPtr<AFGBuildableHologram> WeakHologram)
{
	if (FBuildModeSession *Session = FSessionRegistry::FindPlayerSession(WeakHologram.Get()))
	{
		Session->ReturnToStart();
	}
}
