#pragma once

#include "CoreMinimal.h"
#include "BuildModes/PlacementProblems.h"
#include "BuildModes/SlopeBuildModes.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/BuildModeSession.h"
#include "Placement/PlacedStart.h"

template <typename RequestType, typename PlannerType>
class TPlacedStartSession : public TPlannedBuildModeSession<RequestType, PlannerType>
{
	using Super = TPlannedBuildModeSession<RequestType, PlannerType>;

public:
	TPlacedStartSession(AFGBuildableHologram& InHologram, const USlopeBuilderBuildMode* InBuildMode, int32 InEndHeightSteps)
		: Super(InHologram, InBuildMode, InEndHeightSteps)
		, LaneCount(InBuildMode ? InBuildMode->LaneCount : 1)
	{
	}

protected:
	virtual RequestType RequestTowardsAim() = 0;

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

	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override
	{
		if (this->Step == ESessionStep::ChoosingStart && !this->IsBuildRequested())
		{
			if (const AFGBuildableHologram* Owner = this->GetHologram())
			{
				FPlacedStart::CollectLanesBeside(*Owner, this->LastHit, LaneCount, this->Foundation.Size, OutWorldTransforms);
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
		return LaneCount;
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

	int32 LaneCount = 1;
	FPlacedStart Start;
};
