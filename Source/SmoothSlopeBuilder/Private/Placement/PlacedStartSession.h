#pragma once

#include "CoreMinimal.h"
#include "BuildModes/PlacementProblems.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/BuilderSettings.h"
#include "Placement/BuildModeSession.h"
#include "Placement/PlacedStart.h"
#include "Placement/SettingKeys.h"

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
		OutRows.Add(FSettingRow{
			FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.Width", "Width: {0}"), LaneCount()),
			FText::Format(NSLOCTEXT("SmoothSlopeBuilder", "Setting.WidthKeys", "{0} / {1}"),
				FSettingKeys::WiderKey.GetDisplayName(), FSettingKeys::NarrowerKey.GetDisplayName())});
	}

protected:
	virtual RequestType RequestTowardsAim() = 0;

	static int32 LaneCount()
	{
		return FBuilderSettings::Local().GetWidth();
	}

	virtual bool PinHologramForCurrentStep() override
	{
		if (this->Step == ESessionStep::ChoosingStart)
		{
			return false;
		}
		this->UpdatePlan(RequestTowardsAim());
		this->PinHologramAt(Start.GetTransform());
		return true;
	}

	virtual bool FollowLockedHologram() override
	{
		const AFGBuildableHologram* Owner = this->GetHologram();
		if (!Owner)
		{
			return false;
		}
		const FVector NudgeOffset = Owner->GetActorLocation() - Start.GetTransform().GetLocation();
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
			if (const AFGBuildableHologram* Owner = this->GetHologram())
			{
				FPlacedStart::CollectLanesBeside(*Owner, this->LastHit, LaneCount(), this->Foundation.Size, OutWorldTransforms);
			}
			return;
		}
		for (const FPlannedFoundation& PlannedFoundation : this->Plan.Foundations)
		{
			if (!PlannedFoundation.bIsStartFoundation)
			{
				OutWorldTransforms.Add(PlannedFoundation.Transform);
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
		Start = FPlacedStart::TakeFrom(*Owner, this->LastHit);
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
