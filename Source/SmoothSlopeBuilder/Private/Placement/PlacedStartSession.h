#pragma once

#include "CoreMinimal.h"
#include "BuildModes/PlacementProblems.h"
#include "Config/BuilderConfig.h"
#include "Geometry/LevelDirections.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/BuilderSettings.h"
#include "Placement/BuildModeSession.h"
#include "Placement/PlacedStart.h"
#include "Placement/SettingKeys.h"
#include "Placement/StartPose.h"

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

	virtual void AddSettingRows(TArray<FSettingRow>& OutRows) const override
	{
		Super::AddSettingRows(OutRows);
		const FText LanesLabel = StartPose() == EStartPose::OnEdge
			? NSLOCTEXT("SmoothSlopeBuilder", "Setting.Rows", "Height: {0} {0}|plural(one=row,other=rows)")
			: NSLOCTEXT("SmoothSlopeBuilder", "Setting.Width", "Width: {0}");
		OutRows.Add(FSettingRow{
			FText::Format(LanesLabel, LaneCount()),
			FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.WidthKeys", "{0} / {1}"),
				FBuilderConfig::WiderKey().GetDisplayName(), FBuilderConfig::NarrowerKey().GetDisplayName())});
	}

protected:
	virtual RequestType RequestTowardsAim() = 0;
	virtual EStartPose StartPose() const { return EStartPose::Flat; }

	virtual FTransform StartPieceTransform() const
	{
		return FTransform(FRotator(0.0, this->PlannedRequest.YawDegrees, 0.0), this->PlannedRequest.StartPivot);
	}

	static int32 LaneCount()
	{
		return FBuilderSettings::Local().GetWidth();
	}

	FVector LevelChordToAim() const
	{
		const FVector StartPivot = Start.GetTransform().GetLocation();
		return FVector(this->AimPoint.X - StartPivot.X, this->AimPoint.Y - StartPivot.Y, 0.0);
	}

	int32 ExitSideTowardAim() const
	{
		return this->Piece.ExitSideToward(FLevelDirections::GridAround(Start.GetTransform().Rotator().Yaw), LevelChordToAim());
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
			return false;
		}
		this->UpdatePlan(RequestTowardsAim());
		this->PinHologramAt(this->Piece.ToBuildable(StartPieceTransform()));
		return true;
	}

	virtual bool FollowLockedHologram() override
	{
		const AFGBuildableHologram* Owner = this->GetHologram();
		if (!Owner)
		{
			return false;
		}
		const FVector PinnedLocation = this->bHasPlannedRequest ? this->PlannedRequest.StartPivot : Start.GetTransform().GetLocation();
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
			if (Owner && StartPose() != EStartPose::OnEdge)
			{
				FPlacedStart::CollectLanesBeside(*Owner, this->LastHit, LaneCount(), this->Piece, OutWorldTransforms);
			}
			return;
		}
		for (const FPlannedFoundation& PlannedFoundation : this->Plan.Foundations)
		{
			if (!PlannedFoundation.bIsStartFoundation)
			{
				OutWorldTransforms.Add(this->Piece.ToBuildable(PlannedFoundation.Transform));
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
		Start = FPlacedStart::TakeFrom(*Owner, this->LastHit, this->Piece);
		return true;
	}

	virtual int32 FoundationsBeforeStartIsChosen() const override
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
};
