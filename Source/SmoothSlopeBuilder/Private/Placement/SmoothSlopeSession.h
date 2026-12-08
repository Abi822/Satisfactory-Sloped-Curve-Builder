#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopeRequest.h"
#include "Geometry/SmoothSlopePlanner.h"
#include "Placement/BuildModeSession.h"

class FSmoothSlopeSession : public TPlannedBuildModeSession<FSlopeRequest, FSmoothSlopePlanner>
{
public:
	FSmoothSlopeSession(AFGBuildableHologram& InHologram, const USlopeBuilderBuildMode* InBuildMode, int32 InEndHeightSteps);

	virtual EBuildKind GetKind() const override { return EBuildKind::SmoothSlope; }

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual int32 FoundationsBeforeStartIsChosen() const override { return LaneCount; }
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	FSlopeRequest RequestTowardsAim();
	bool TryEndOnAimedRamp(FSlopeRequest& Request) const;
	void CollectLanesBesideStart(TArray<FTransform>& OutWorldTransforms) const;

	int32 LaneCount = 1;
	FTransform StartTransform;
};
