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
	TPlacedStartSession(AFGBuildableHologram &InHologram, const FSessionCarryOver &CarryOver)
		: Super(InHologram, CarryOver)
	{
		if (CarryOver.Start)
		{
			Start = *CarryOver.Start;
			Step = ESessionStep::ChoosingEnd;
		}
	}

	virtual FSessionCarryOver CarryOver() const override
	{
		FSessionCarryOver Carried = Super::CarryOver();
		if (IsChoosingEnd())
		{
			Carried.Start = Start;
		}
		return Carried;
	}

	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const override
	{
		Super::AddKeyPanelRows(OutRows);
		OutRows.Add(FKeyPanelRows::Lanes(LaneCount(), StartPose() == EStartPose::OnEdge));
	}

protected:
	using Super::AimPoint;
	using Super::EndNudge;
	using Super::GetHologram;
	using Super::IsChoosingEnd;
	using Super::IsChoosingStart;
	using Super::LastHit;
	using Super::Piece;
	using Super::PinHologramAt;
	using Super::Plan;
	using Super::PlannedRequest;
	using Super::Step;
	using Super::UpdatePlan;

	virtual RequestType RequestTowardsAim() = 0;
	virtual EStartPose StartPose() const { return EStartPose::Flat; }

	virtual FTransform StartPieceTransform(const RequestType &Request) const
	{
		return Request.StartTransform();
	}

	static int32 LaneCount()
	{
		return FBuilderChoices::Local().GetWidth();
	}

	FVector AimedEnd() const
	{
		return AimPoint + EndNudge;
	}

	FVector LevelOffsetToAim() const
	{
		const FVector Offset = AimedEnd() - Start.GetTransform().GetLocation();
		return FVector(Offset.X, Offset.Y, 0.0);
	}

	int32 ExitSideTowardAim() const
	{
		return Piece.ExitSideToward(FLevelDirections::GridAround(Start.GetTransform().Rotator().Yaw), LevelOffsetToAim());
	}

	RequestType RequestLeaving(int32 ExitSide) const
	{
		const FTransform &StartTransform = Start.GetTransform();
		RequestType Request;
		Request.StartPivot = StartTransform.GetLocation() + FVector::UpVector * Piece.StartLift(StartPose());
		Request.YawDegrees = StartTransform.Rotator().Yaw;
		Request.ExitSide = ExitSide;
		Request.LaneCount = LaneCount();
		Request.PieceSize = Piece.GetSize();
		if (Piece.FollowsPathHeading())
		{
			Request.YawDegrees = FRotator::NormalizeAxis(Request.YawDegrees + 90.0 * ExitSide);
			Request.ExitSide = 0;
		}
		return Request;
	}

	virtual bool PinHologramForCurrentStep() override
	{
		if (Step == ESessionStep::ChoosingStart)
		{
			return PinAtEdgeNearAim();
		}
		EndNudge = FVector::ZeroVector;
		Start.FitTo(Piece, StartPose());
		UpdatePlan(RequestTowardsAim());
		PinHologramAt(Piece.ToBuildable(StartPieceTransform(PlannedRequest)));
		return true;
	}

	bool PinAtEdgeNearAim()
	{
		EdgeStart = FPlacedStart::OnEdgeNearAim(LastHit, Piece, StartPose(), this->VanillaSnapThisFrame());
		if (!EdgeStart)
		{
			return false;
		}
		Start = *EdgeStart;
		const bool bStandsFlatPiece = StartPose() == EStartPose::Flat;
		PinHologramAt(Piece.ToBuildable(bStandsFlatPiece ? Start.StandingOnEdge(Piece) : StartPieceTransform(RequestTowardsAim())));
		return true;
	}

	virtual bool FollowLockedHologram() override
	{
		const bool bWasNudged = this->FollowEndNudge();
		const bool bPlanChanged = UpdatePlan(RequestTowardsAim());
		return bWasNudged || bPlanChanged;
	}

	virtual void CollectPreview(TArray<FTransform> &OutWorldTransforms) override
	{
		if (IsChoosingStart())
		{
			this->ShowHologram();
			AddLanesBesideHologram(OutWorldTransforms);
			return;
		}
		this->HideHologram();
		this->AddPlannedPieces(OutWorldTransforms);
	}

	void AddLanesBesideHologram(TArray<FTransform> &OutWorldTransforms) const
	{
		const AFGBuildableHologram *Owner = GetHologram();
		if (Owner && StartPose() != EStartPose::OnEdge)
		{
			StartUnder(*Owner).AddLanesBeside(Owner->GetActorTransform(), LaneCount(), Piece, OutWorldTransforms);
		}
	}

	FPlacedStart StartUnder(const AFGBuildableHologram &PlacedHologram) const
	{
		return EdgeStart ? *EdgeStart : FPlacedStart::TakeFrom(PlacedHologram, LastHit, Piece);
	}

	virtual bool TryChooseStart() override
	{
		AFGBuildableHologram *Owner = GetHologram();
		if (!Owner || !Owner->CanConstruct())
		{
			return false;
		}
		Start = StartUnder(*Owner);
		if (EdgeStart)
		{
			Start.MoveBy(this->NudgeSincePinned());
		}
		return true;
	}

	virtual int32 PiecesBeforeStartIsChosen() const override
	{
		return LaneCount();
	}

	virtual void ApplyPlacementMessages() override
	{
		AFGBuildableHologram *Owner = GetHologram();
		const TSubclassOf<UFGConstructDisqualifier> Problem = FPlacementProblems::DisqualifierFor(Plan.Problem);
		if (!Owner || !Problem || !this->ShowsWholePlan())
		{
			return;
		}
		TArray<TSubclassOf<UFGConstructDisqualifier>> ShownProblems;
		Owner->GetConstructDisqualifiers(ShownProblems);
		if (!ShownProblems.Contains(Problem))
		{
			Owner->AddConstructDisqualifier(Problem);
			Owner->SetPlacementMaterialState(EHologramMaterialState::HMS_ERROR);
		}
	}

	FPlacedStart Start;
	TOptional<FPlacedStart> EdgeStart;
};
