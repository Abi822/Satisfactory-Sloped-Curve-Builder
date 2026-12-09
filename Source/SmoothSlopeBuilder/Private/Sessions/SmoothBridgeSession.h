#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Bridge/SmoothBridgePlanner.h"
#include "Pieces/AimedFoundation.h"
#include "Preview/HiddenHologramMeshes.h"
#include "Sessions/PlannedBuildModeSession.h"

class FSmoothBridgeSession : public TPlannedBuildModeSession<FBridgeRequest, FSmoothBridgePlanner>
{
public:
	using TPlannedBuildModeSession::TPlannedBuildModeSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::SmoothBridge; }
	virtual void End() override;

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual int32 PiecesBeforeStartIsChosen() const override { return 1; }
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	bool CanPickAimedFoundation() const;
	void UpdatePlanToAimedFoundation();
	double RoomAcross(const FAimedFoundation& Foundation, const FVector& Across) const;
	FVector SpotOn(const FAimedFoundation& Foundation) const;
	FTransform MarkerAt(const FAimedFoundation& Foundation, const FVector& Spot) const;
	static FBridgeEnd RoundedBridgeEnd(const FFoundationEdge& Edge);
	static TOptional<FVector> EntryDirectionInto(const FAimedFoundation& EndFoundation, const FVector& Direction, const FVector& StartEdge);
	static int32 QuarterTurnsBetween(const FVector& Direction, const FVector& EntryDirection);

	TOptional<FAimedFoundation> AimedFoundation;
	TOptional<FAimedFoundation> PickedFoundation;
	FVector LandingSpot = FVector::ZeroVector;
	FHiddenHologramMeshes HiddenMeshes;
};
