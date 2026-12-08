#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "Geometry/FoundationDimensions.h"
#include "Geometry/SlopePlan.h"

class AActor;
class AFGBuildableHologram;
class AFGHologram;
class USlopeBuilderBuildMode;
struct FNetConstructionID;

enum class EBuildKind : uint8
{
	None,
	SmoothSlope,
	SmoothBridge,
};

enum class ESessionStep : uint8
{
	ChoosingStart,
	ChoosingEnd,
};

class FBuildModeSession
{
public:
	FBuildModeSession(AFGBuildableHologram& InHologram, const USlopeBuilderBuildMode* InBuildMode, int32 InEndHeightSteps);
	virtual ~FBuildModeSession() = default;

	bool IsOwnedBy(const AFGHologram* Candidate) const;
	bool IsStale() const { return !Hologram.IsValid(); }
	bool IsInBuildMode(const USlopeBuilderBuildMode* Candidate) const { return BuildMode == Candidate; }
	bool WasReceivedFromClient() const { return bReceivedFromClient; }
	bool IsBuildRequested() const { return bBuildRequested; }
	int32 GetEndHeightSteps() const { return EndHeightSteps; }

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
	virtual void ApplyPlacementMessages() = 0;
	virtual bool IsRequestWithinLimits() const = 0;
	virtual FSlopePlan PlanRequest() const = 0;
	virtual FString DescribeBuild() const = 0;

	AFGBuildableHologram* GetHologram() const { return Hologram.Get(); }
	FString BuildClassName() const;
	bool ShowsWholePlan() const;
	void PinHologramAt(const FTransform& Transform) const;
	void ResetPlan(ESlopeProblem Problem);
	void ReturnToStart();

	const USlopeBuilderBuildMode* BuildMode = nullptr;
	FFoundationDimensions Foundation;
	ESessionStep Step = ESessionStep::ChoosingStart;
	FHitResult LastHit;
	FVector AimPoint = FVector::ZeroVector;
	int32 EndHeightSteps = 0;
	FSlopePlan Plan;
	bool bHasPlannedRequest = false;

private:
	void RememberAim(const FHitResult& Hit);
	void PlanReceivedRequestOnce();
	void ScheduleReturnToStart();

	TWeakObjectPtr<AFGBuildableHologram> Hologram;
	bool bBuildRequested = false;
	bool bReceivedFromClient = false;
	bool bReceivedRequestPlanned = false;
	uint64 LastPlacementFrame = 0;
	bool bPinnedThisFrame = false;
	FTimerHandle ReturnToStartTimer;
};

template <typename RequestType, typename PlannerType>
class TPlannedBuildModeSession : public FBuildModeSession
{
public:
	TPlannedBuildModeSession(AFGBuildableHologram& InHologram, const USlopeBuilderBuildMode* InBuildMode, int32 InEndHeightSteps)
		: FBuildModeSession(InHologram, InBuildMode, InEndHeightSteps)
	{
	}

	virtual void SerializeRequest(FArchive& Archive) override
	{
		Archive << PlannedRequest;
		if (Archive.IsLoading())
		{
			PlannedRequest.Foundation = Foundation;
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

	void UpdatePlan(const RequestType& Request)
	{
		if (bHasPlannedRequest && PlannedRequest == Request)
		{
			return;
		}
		PlannedRequest = Request;
		bHasPlannedRequest = true;
		Plan = PlannerType::Plan(PlannedRequest);
	}

	RequestType PlannedRequest;
};
