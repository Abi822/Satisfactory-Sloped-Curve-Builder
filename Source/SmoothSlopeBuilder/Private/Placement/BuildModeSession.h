#pragma once

#include "CoreMinimal.h"
#include "BuildModes/BuildKind.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "Geometry/SlopePlan.h"
#include "Placement/BuildPiece.h"
#include "Placement/PlacedStart.h"
#include "Placement/SettingRow.h"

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
	FBuildModeSession(AFGBuildableHologram& InHologram, const FSessionCarryOver& CarryOver);
	virtual ~FBuildModeSession() = default;

	bool IsOwnedBy(const AFGHologram* Candidate) const;
	bool IsStale() const { return !Hologram.IsValid(); }
	bool WasReceivedFromClient() const { return bReceivedFromClient; }
	bool IsBuildRequested() const { return bBuildRequested; }
	virtual FSessionCarryOver CarryOver() const;
	virtual void AddSettingRows(TArray<FSettingRow>& OutRows) const;

	bool PlaceHologram(const FHitResult& Hit);
	void RefreshPreview(const FHitResult& Hit);
	bool HandlePrimaryClick();
	bool HandleSecondaryClick();
	bool HandleScroll(int32 Delta);
	int32 GetCostMultiplier();
	void UpdatePlacementMessages();
	AActor* Construct(TArray<AActor*>& OutChildren, FNetConstructionID ConstructionId);
	void AcceptReceivedRequest(FArchive& Archive);
	virtual void End();

	virtual EBuildKind GetKind() const = 0;
	virtual void SerializeRequest(FArchive& Archive) = 0;

protected:
	virtual bool PinHologramForCurrentStep() = 0;
	virtual void CollectPreview(TArray<FTransform>& OutWorldTransforms) = 0;
	virtual bool TryChooseStart() = 0;
	virtual void ScrollWhileChoosingEnd(int32 Delta) = 0;
	virtual int32 FoundationsBeforeStartIsChosen() const = 0;
	virtual bool FollowLockedHologram() { return false; }
	virtual void ApplyPlacementMessages() = 0;
	virtual bool IsRequestWithinLimits() const = 0;
	virtual FSlopePlan PlanRequest() const = 0;
	virtual FString DescribeBuild() const = 0;

	AFGBuildableHologram* GetHologram() const { return Hologram.Get(); }
	FString BuildClassName() const;
	bool ShowsWholePlan() const;
	bool IsHeldInPlace() const;
	void PinHologramAt(const FTransform& Transform);
	void ResetPlan(ESlopeProblem Problem);
	void ReturnToStart();

	FBuildPiece Piece;
	ESessionStep Step = ESessionStep::ChoosingStart;
	FHitResult LastHit;
	FVector AimPoint = FVector::ZeroVector;
	int32 EndHeightSteps = 0;
	FSlopePlan Plan;
	bool bHasPlannedRequest = false;

private:
	void RememberAim(const FHitResult& Hit);
	void ShowPreview();
	void FollowWhileHeld();
	void KeepPinnedRotation() const;
	void PlanReceivedRequestOnce();
	void ScheduleReturnToStart();

	TWeakObjectPtr<AFGBuildableHologram> Hologram;
	bool bBuildRequested = false;
	bool bReceivedFromClient = false;
	bool bReceivedRequestPlanned = false;
	uint64 LastPlacementFrame = 0;
	TOptional<FQuat> PinnedRotation;
	bool bPinnedThisFrame = false;
	FTimerHandle ReturnToStartTimer;
};

template <typename RequestType, typename PlannerType>
class TPlannedBuildModeSession : public FBuildModeSession
{
public:
	TPlannedBuildModeSession(AFGBuildableHologram& InHologram, const FSessionCarryOver& CarryOver)
		: FBuildModeSession(InHologram, CarryOver)
	{
	}

	virtual void SerializeRequest(FArchive& Archive) override
	{
		Archive << PlannedRequest;
		if (Archive.IsLoading())
		{
			PlannedRequest.PieceSize = Piece.GetSize();
		}
	}

protected:
	virtual bool IsRequestWithinLimits() const override
	{
		return PlannedRequest.IsWithinLimits();
	}

	virtual FSlopePlan PlanRequest() const override
	{
		return PlannerType::Plan(PlannedRequest);
	}

	bool UpdatePlan(const RequestType& Request)
	{
		if (bHasPlannedRequest && PlannedRequest == Request)
		{
			return false;
		}
		PlannedRequest = Request;
		bHasPlannedRequest = true;
		Plan = PlannerType::Plan(PlannedRequest);
		return true;
	}

	RequestType PlannedRequest;
};
