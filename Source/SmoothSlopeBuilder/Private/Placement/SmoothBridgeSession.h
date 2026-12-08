#pragma once

#include "CoreMinimal.h"
#include "Geometry/BridgeRequest.h"
#include "Geometry/SmoothBridgePlanner.h"
#include "Placement/AimedFoundation.h"
#include "Placement/BuildModeSession.h"
#include "Placement/HologramPreview.h"

class FSmoothBridgeSession : public TPlannedBuildModeSession<FBridgeRequest, FSmoothBridgePlanner>
{
public:
	using TPlannedBuildModeSession::TPlannedBuildModeSession;

	virtual EBuildKind GetKind() const override { return EBuildKind::SmoothBridge; }
	virtual void End() override;

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override {}
	virtual int32 FoundationsBeforeStartIsChosen() const override { return 1; }
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	bool CanPickAimedFoundation() const;
	void UpdatePlanToAimedFoundation();
	static FBridgeEnd RoundedBridgeEnd(const FFoundationEdge& Edge);

	TOptional<FAimedFoundation> AimedFoundation;
	TOptional<FAimedFoundation> PickedFoundation;
	FHiddenHologramMeshes HiddenMeshes;
};
