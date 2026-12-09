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
	virtual void AddKeyPanelRows(TArray<FKeyPanelRow>& OutRows) const override;
	virtual void End() override;

protected:
	virtual bool PinHologramForCurrentStep() override;
	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) override;
	virtual bool TryChooseStart() override;
	virtual int32 PiecesBeforeStartIsChosen() const override { return 1; }
	virtual bool FollowLockedHologram() override;
	virtual void ApplyPlacementMessages() override;
	virtual FString DescribeBuild() const override;

private:
	bool CanPickAimedSupport() const;
	void UpdatePlanToAimedSupport();
	double RoomAcross(const FAimedSupport& Support, const FVector& Across) const;
	FVector SpotOn(const FAimedSupport& Support) const;
	FTransform MarkerAt(const FAimedSupport& Support, const FVector& Spot) const;
	bool SnapsToChosenEdge(const FAimedSupport& Support) const;
	bool ShowsHologramAsStart() const;
	TOptional<FSnappedEdge> SnappedEdgeOn(const FAimedSupport& Support) const;
	double StartUprightInset() const;
	FTransform LeavingPieceAt(const FSupportEdge& Edge, const FVector& PathDirection, double UprightInset) const;
	TOptional<FTransform> LeavingPieceOn(const TOptional<FSnappedEdge>& SnappedEdge) const;
	FTransform ArrivingPieceAt(const FSupportEdge& Edge, const FVector& PathDirection) const;
	void AddMarker(const FAimedSupport& Support, const FVector& Spot, const TOptional<FTransform>& EdgePiece, TArray<FTransform>& OutWorldTransforms) const;
	static FBridgeEnd RoundedBridgeEnd(const FSupportEdge& Edge);
	static TOptional<FVector> EntryDirectionInto(const FAimedSupport& EndSupport, const FVector& Direction, const FVector& StartEdge);
	static int32 QuarterTurnsBetween(const FVector& Direction, const FVector& EntryDirection);

	TOptional<FAimedSupport> AimedSupport;
	TOptional<FAimedSupport> PickedSupport;
	TOptional<FSnappedEdge> AimedEdge;
	TOptional<FSnappedEdge> PickedEdge;
	FVector StartPinnedLocation = FVector::ZeroVector;
	FVector LandingSpot = FVector::ZeroVector;
	TOptional<FTransform> StartEdgePiece;
	TOptional<FTransform> EndEdgePiece;
	FHiddenHologramMeshes HiddenMeshes;
};
