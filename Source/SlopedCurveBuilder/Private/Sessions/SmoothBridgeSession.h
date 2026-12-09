#pragma once

#include "CoreMinimal.h"
#include "Geometry/Bridge/BridgeRequest.h"
#include "Geometry/Bridge/SmoothBridgePlanner.h"
#include "Pieces/AimedSupport.h"
#include "Pieces/SnappedEdge.h"
#include "Preview/HiddenHologramMeshes.h"
#include "Sessions/PlannedBuildModeSession.h"

class FSmoothBridgeSession : public TPlannedBuildModeSession<FBridgeRequest, FSmoothBridgePlanner>
{
public:
	using TPlannedBuildModeSession::TPlannedBuildModeSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::SmoothBridge; }
	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const override;
	virtual void End() override;

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform> &OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual int32 PiecesBeforeStartIsChosen() const override { return 1; }
	virtual bool FollowLockedHologram() override;
	virtual bool LaysWidthAlongPath() const override;
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	bool CanPickAimedSupport() const;
	bool BuildsArch() const;
	EBuildProblem EndNotAimedProblem() const;
	bool IsEndAimed() const;
	void UpdatePlanToAimedSupport();
	void UpdateArchPlanToAimedSupport();
	double RoomAcross(const FAimedSupport &Support, const FVector &Across) const;
	double SidewaysOffsetFittingBoth(const FVector &StartRight, const FVector &EndRight) const;
	FVector SpotOn(const FAimedSupport &Support) const;
	FTransform MarkerOn(const FAimedSupport &Support) const;
	bool SnapsToChosenEdge(const FAimedSupport &Support) const;
	bool ShowsHologramAsStart() const;
	TOptional<FSnappedEdge> SnappedEdgeOn(const FAimedSupport &Support) const;
	TOptional<FTransform> LeavingPieceOn(const TOptional<FSnappedEdge> &Edge) const;
	void AddMarker(const FAimedSupport &Support, const TOptional<FTransform> &EdgePiece, TArray<FTransform> &OutWorldTransforms) const;
	static FBridgeEnd RoundedBridgeEnd(const FSupportEdge &Edge);
	static TOptional<FVector> EntryDirectionInto(const FAimedSupport &EndSupport, const FVector &Direction, const FVector &StartEdge);
	static int32 QuarterTurnsBetween(const FVector &Direction, const FVector &EntryDirection);

	TOptional<FAimedSupport> AimedSupport;
	TOptional<FAimedSupport> PickedSupport;
	TOptional<FSnappedEdge> AimedEdge;
	TOptional<FSnappedEdge> PickedEdge;
	TOptional<FSnappedEdge> LeavingEdge;
	FVector EndNudge = FVector::ZeroVector;
	TOptional<FTransform> EndEdgePiece;
	FHiddenHologramMeshes HiddenMeshes;
};
