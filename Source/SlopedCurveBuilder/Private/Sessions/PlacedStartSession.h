#pragma once

#include "CoreMinimal.h"
#include "BuildGun/PlacementProblems.h"
#include "Choices/BuilderChoices.h"
#include "Geometry/Common/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "KeyPanel/KeyPanelRows.h"
#include "Pieces/StartPose.h"
#include "Sessions/PlacedStart.h"
#include "Sessions/PlannedBuildModeSession.h"

template <typename RequestType, typename PlannerType>
class TPlacedStartSession : public TPlannedBuildModeSession<RequestType, PlannerType>
{
	using Super = TPlannedBuildModeSession<RequestType, PlannerType>;

public:
	TPlacedStartSession(AFGBuildableHologram& InHologram, const FSessionCarryOver& CarryOver)
		: Super(InHologram, CarryOver)
	{
		if (CarryOver.Start)
		{
			Start = *CarryOver.Start;
			this->Step = ESessionStep::ChoosingEnd;
		}
	}

	virtual FSessionCarryOver CarryOver() const override
	{
		FSessionCarryOver Carried = Super::CarryOver();
		if (this->Step == ESessionStep::ChoosingEnd && !this->IsBuildRequested())
		{
			Carried.Start = Start;
		}
		return Carried;
	}

	virtual void AddKeyPanelRows(TArray<FKeyPanelRow>& OutRows) const override
	{
		Super::AddKeyPanelRows(OutRows);
		OutRows.Add(FKeyPanelRows::Lanes(LaneCount(), StartPose() == EStartPose::OnEdge));
	}

protected:
	virtual RequestType RequestTowardsAim() = 0;
	virtual EStartPose StartPose() const { return EStartPose::Flat; }

	virtual FTransform StartPieceTransform(const RequestType& Request) const
	{
		return FTransform(FRotator(0.0, Request.YawDegrees, 0.0), Request.StartPivot);
	}

	static int32 LaneCount()
	{
		return FBuilderChoices::Local().GetWidth();
	}

	FVector LevelOffsetToAim() const
	{
		const FVector StartPivot = Start.GetTransform().GetLocation();
		return FVector(this->AimPoint.X - StartPivot.X, this->AimPoint.Y - StartPivot.Y, 0.0);
	}

	int32 ExitSideTowardAim() const
	{
		return this->Piece.ExitSideToward(FLevelDirections::GridAround(Start.GetTransform().Rotator().Yaw), LevelOffsetToAim());
	}

	RequestType RequestLeaving(int32 ExitSide) const
	{
		const FTransform& StartTransform = Start.GetTransform();
		const double StartYaw = StartTransform.Rotator().Yaw;
		const bool bTurnsAlongPath = this->Piece.FollowsPathHeading();
		RequestType Request;
		Request.StartPivot = StartTransform.GetLocation() + FVector::UpVector * this->Piece.StartLift(StartPose());
		Request.YawDegrees = bTurnsAlongPath ? FRotator::NormalizeAxis(StartYaw + 90.0 * ExitSide) : StartYaw;
		Request.ExitSide = bTurnsAlongPath ? 0 : ExitSide;
		Request.LaneCount = LaneCount();
		Request.PieceSize = this->Piece.GetSize();
		return Request;
	}

	virtual bool PinHologramForCurrentStep() override
	{
		if (this->Step == ESessionStep::ChoosingStart)
		{
			return PinAtEdgeStartNearAim();
		}
		this->UpdatePlan(RequestTowardsAim());
		this->PinHologramAt(this->Piece.ToBuildable(StartPieceTransform(this->PlannedRequest)));
		return true;
	}

	bool PinAtEdgeStartNearAim()
	{
		EdgeStartNearAim = FPlacedStart::OnSupportEdgeNearAim(this->LastHit, this->Piece, StartPose(), this->VanillaSnapThisFrame());
		if (!EdgeStartNearAim)
		{
			return false;
		}
		Start = *EdgeStartNearAim;
		const FTransform PinnedTransform = this->Piece.ToBuildable(StartPieceTransform(RequestTowardsAim()));
		EdgeStartPinnedLocation = PinnedTransform.GetLocation();
		this->PinHologramAt(PinnedTransform);
		return true;
	}

	virtual bool FollowLockedHologram() override
	{
		const AFGBuildableHologram* Owner = this->GetHologram();
		if (!Owner)
		{
			return false;
		}
		const FVector PinnedLocation = this->bHasPlannedRequest ? this->Piece.ToBuildable(StartPieceTransform(this->PlannedRequest)).GetLocation() : Start.GetTransform().GetLocation();
		const FVector NudgeOffset = Owner->GetActorLocation() - PinnedLocation;
		const bool bWasNudged = !NudgeOffset.IsNearlyZero(0.01);
		if (bWasNudged)
		{
			Start.MoveBy(NudgeOffset);
			this->AimPoint += NudgeOffset;
		}
		return this->UpdatePlan(RequestTowardsAim()) || bWasNudged;
	}

	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override
	{
		if (this->Step == ESessionStep::ChoosingStart && !this->IsBuildRequested())
		{
			const AFGBuildableHologram* Owner = this->GetHologram();
			if (!Owner || StartPose() == EStartPose::OnEdge)
			{
				return;
			}
			if (EdgeStartNearAim)
			{
				FPlacedStart::CollectLanesBeside(Owner->GetActorTransform(), EdgeStartNearAim->LaneRight(), LaneCount(), this->Piece, OutWorldTransforms);
				return;
			}
			FPlacedStart::CollectLanesBeside(*Owner, this->LastHit, LaneCount(), this->Piece, OutWorldTransforms);
			return;
		}
		for (const FPlannedPiece& PlannedPiece : this->Plan.Pieces)
		{
			if (!PlannedPiece.bIsStartPiece)
			{
				OutWorldTransforms.Add(this->Piece.ToBuildable(PlannedPiece));
			}
		}
	}

	virtual bool TryChooseStart() override
	{
		AFGBuildableHologram* Owner = this->GetHologram();
		if (!Owner || !Owner->CanConstruct())
		{
			return false;
		}
		this->ReturnToStart();
		if (EdgeStartNearAim)
		{
			Start = *EdgeStartNearAim;
			Start.MoveBy(Owner->GetActorLocation() - EdgeStartPinnedLocation);
		}
		else
		{
			Start = FPlacedStart::TakeFrom(*Owner, this->LastHit, this->Piece);
		}
		this->ReleaseHologramLock();
		return true;
	}

	virtual int32 PiecesBeforeStartIsChosen() const override
	{
		return LaneCount();
	}

	virtual void ApplyPlacementMessages() override
	{
		AFGBuildableHologram* Owner = this->GetHologram();
		if (!Owner || !this->ShowsWholePlan())
		{
			return;
		}
		const TSubclassOf<UFGConstructDisqualifier> Problem = FPlacementProblems::DisqualifierFor(this->Plan.Problem);
		if (!Problem)
		{
			return;
		}
		TArray<TSubclassOf<UFGConstructDisqualifier>> ShownProblems;
		Owner->GetConstructDisqualifiers(ShownProblems);
		if (ShownProblems.Contains(Problem))
		{
			return;
		}
		Owner->AddConstructDisqualifier(Problem);
		Owner->SetPlacementMaterialState(EHologramMaterialState::HMS_ERROR);
	}

	FPlacedStart Start;
	TOptional<FPlacedStart> EdgeStartNearAim;
	FVector EdgeStartPinnedLocation = FVector::ZeroVector;
};
