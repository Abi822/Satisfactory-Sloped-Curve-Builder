#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Bridge/SmoothBridgePlanner.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/SnappedEdge.h"
#include "Sessions/PlannedBuildModeSession.h"

class FSmoothBridgeSession : public TPlannedBuildModeSession<FBridgeRequest, FSmoothBridgePlanner>
{
public:
	using TPlannedBuildModeSession::TPlannedBuildModeSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::SmoothBridge; }
	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const override;

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform> &OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual int32 PiecesBeforeStartIsChosen() const override { return 1; }
	virtual bool FollowLockedHologram() override;
	virtual bool WantsWidthAlongPath() const override;
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	bool CanPickAimedSupport() const;
	bool BuildsArch() const;
	bool SnapsToChosenEdge(const FAimedSupport &Support) const;
	EBuildProblem EndNotAimedProblem() const;
	bool PinAtAimedSupport();
	bool PinAtPickedSupport();
	void UpdatePlanToAimedSupport();
	TOptional<FBridgeRequest> RequestTowardsAim();
	TOptional<FBridgeRequest> RequestAcrossGapFrom(const FSnappedEdge &MiddleOfEdge);
	TOptional<FBridgeRequest> RequestArchFrom(const FSnappedEdge &MiddleOfEdge);
	FBridgeRequest RequestAlong(const FVector &Direction, double LargestMiddleLift) const;
	double SidewaysOffsetFittingBoth(const FVector &StartRight, const FVector &EndRight) const;
	FTransform LeavingPieceOn(const FSnappedEdge &Edge) const;
	void AddMarker(const FAimedSupport &Support, const TOptional<FTransform> &EdgePiece, TArray<FTransform> &OutWorldTransforms) const;
	static FBridgeEnd RoundedBridgeEnd(const FSupportEdge &Edge);
	static TOptional<FVector> EntryDirectionInto(const FAimedSupport &EndSupport, const FVector &Direction, const FVector &StartEdge);
	static const TCHAR *DescribeBend(const FBridgeRequest &Request);

	TOptional<FAimedSupport> AimedSupport;
	TOptional<FAimedSupport> PickedSupport;
	TOptional<FSnappedEdge> AimedEdge;
	TOptional<FSnappedEdge> PickedEdge;
	TOptional<FSnappedEdge> LeavingEdge;
	TOptional<FTransform> EndEdgePiece;
};
