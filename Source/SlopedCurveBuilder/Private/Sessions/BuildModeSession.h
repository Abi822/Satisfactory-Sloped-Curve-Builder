#pragma once

#include "CoreMinimal.h"
#include "Choices/BuildShape.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "Geometry/Common/BuildPlan.h"
#include "KeyPanel/KeyPanelRow.h"
#include "Pieces/BuildPiece.h"
#include "Preview/HiddenHologramMeshes.h"
#include "Sessions/PlacedStart.h"

class AActor;
class AFGBuildableHologram;
class AFGHologram;
struct FNetConstructionID;

enum class ESessionStep : uint8
{
	ChoosingStart,
	ChoosingEnd,
};

struct FSessionCarryOver
{
	int32 EndHeightSteps = 0;
	TOptional<FPlacedStart> Start;
};

class FBuildModeSession
{
public:
	FBuildModeSession(AFGBuildableHologram &InHologram, const FSessionCarryOver &CarryOver);
	virtual ~FBuildModeSession() = default;

	bool IsOwnedBy(const AFGHologram *Candidate) const;
	bool IsStale() const { return !Hologram.IsValid(); }
	bool WasReceivedFromClient() const { return bReceivedFromClient; }
	bool IsBuildRequested() const { return bBuildRequested; }
	virtual FSessionCarryOver CarryOver() const;
	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const;

	bool WantsVanillaSnap() const;
	void RememberVanillaSnap(bool bSnapped, const FTransform &SnappedTransform);
	bool PlaceHologram(const FHitResult &Hit);
	void RefreshPreview(const FHitResult &Hit);
	bool HandlePrimaryClick();
	bool HandleSecondaryClick();
	bool HandleScroll(int32 Delta);
	int32 GetCostMultiplier();
	void UpdatePlacementMessages();
	AActor *Construct(TArray<AActor *> &OutChildren, FNetConstructionID ConstructionId);
	void AcceptReceivedRequest(FArchive &Archive);
	void End();

	virtual EBuildShape GetShape() const = 0;
	virtual void SerializeRequest(FArchive &Archive) = 0;

protected:
	virtual bool PinHologramForCurrentStep() = 0;
	virtual void CollectPreview(TArray<FTransform> &OutWorldTransforms) = 0;
	virtual bool TryChooseStart() = 0;
	virtual void ScrollWhileChoosingEnd(int32 Delta) {}
	virtual int32 PiecesBeforeStartIsChosen() const = 0;
	virtual bool FollowLockedHologram() { return false; }
	virtual bool WantsWidthAlongPath() const { return false; }
	virtual void ApplyPlacementMessages() = 0;
	virtual bool IsRequestWithinLimits() const = 0;
	virtual FBuildPlan PlanRequest() const = 0;
	virtual FString DescribeBuild() const = 0;

	AFGBuildableHologram *GetHologram() const { return Hologram.Get(); }
	FString BuildClassName() const;
	bool IsChoosingStart() const;
	bool IsChoosingEnd() const;
	bool ShowsWholePlan() const;
	bool IsHeldInPlace() const;
	TOptional<FTransform> VanillaSnapThisFrame() const;
	void PinHologramAt(const FTransform &Transform);
	FVector NudgeSincePinned() const;
	bool FollowEndNudge();
	void ResetPlan(EBuildProblem Problem);
	void TurnPiece(bool bWidthAlongPath);
	void HideHologram();
	void ShowHologram();
	void AddPlannedPieces(TArray<FTransform> &OutWorldTransforms) const;
	void AddPlacementRows(TArray<FKeyPanelRow> &OutRows) const;

	FBuildPiece Piece;
	ESessionStep Step = ESessionStep::ChoosingStart;
	FHitResult LastHit;
	FVector AimPoint = FVector::ZeroVector;
	FVector EndNudge = FVector::ZeroVector;
	int32 EndHeightSteps = 0;
	FBuildPlan Plan;
	bool bHasPlannedRequest = false;

private:
	static void ReturnPlayerSessionToStart(TWeakObjectPtr<AFGBuildableHologram> WeakHologram);
	void RememberAim(const FHitResult &Hit);
	void StartChoosingEnd();
	void ReturnToStart();
	void ReleaseHologramLock();
	void ShowPreview();
	void FollowWhileHeld();
	void KeepPinnedRotation() const;
	void PlanReceivedRequestOnce();
	void ScheduleReturnToStart();

	FBuildPiece PieceAsBuilt;
	TWeakObjectPtr<AFGBuildableHologram> Hologram;
	FHiddenHologramMeshes HiddenMeshes;
	bool bBuildRequested = false;
	bool bReceivedFromClient = false;
	bool bReceivedRequestPlanned = false;
	uint64 LastPlacementFrame = 0;
	TOptional<FQuat> PinnedRotation;
	FVector PinnedLocation = FVector::ZeroVector;
	bool bPinnedThisFrame = false;
	FTransform VanillaSnap;
	uint64 VanillaSnapFrame = 0;
	FTimerHandle ReturnToStartTimer;
};
