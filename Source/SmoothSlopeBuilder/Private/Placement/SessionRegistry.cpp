#include "Placement/SessionRegistry.h"

#include "BuildModes/SlopeBuildModes.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/FoundationTypes.h"
#include "Placement/SmoothBridgeSession.h"
#include "Placement/SmoothSlopeSession.h"
#include "Placement/SmoothTurnSession.h"

FSessionRegistry::FRegistryState& FSessionRegistry::State()
{
	static FRegistryState RegistryState;
	return RegistryState;
}

FBuildModeSession* FSessionRegistry::Find(const AFGHologram* Hologram)
{
	if (!Hologram)
	{
		return nullptr;
	}
	TUniquePtr<FBuildModeSession>* Session = State().Sessions.Find(Hologram);
	if (!Session)
	{
		return nullptr;
	}
	if (!(*Session)->IsOwnedBy(Hologram))
	{
		State().Sessions.Remove(Hologram);
		return nullptr;
	}
	return Session->Get();
}

FBuildModeSession* FSessionRegistry::FindPlayerSession(const AFGHologram* Hologram)
{
	FBuildModeSession* Session = Find(Hologram);
	return Session && !Session->WasReceivedFromClient() ? Session : nullptr;
}

FBuildModeSession* FSessionRegistry::SyncPlayerSession(AFGHologram* Hologram)
{
	FBuildModeSession* Session = Hologram ? SyncWithBuildMode(*Hologram) : nullptr;
	return Session && !Session->WasReceivedFromClient() ? Session : nullptr;
}

FBuildModeSession* FSessionRegistry::SyncWithBuildMode(AFGHologram& Hologram)
{
	ForgetDestroyedHolograms();
	FBuildModeSession* Existing = Find(&Hologram);
	if (Existing && Existing->WasReceivedFromClient())
	{
		return Existing;
	}

	AFGBuildableHologram* EligibleHologram = FFoundationTypes::IsEligibleHologram(&Hologram) ? Cast<AFGBuildableHologram>(&Hologram) : nullptr;
	const USlopeBuilderBuildMode* BuildMode = EligibleHologram ? USlopeBuilderBuildMode::ActiveOn(Hologram) : nullptr;
	if (!BuildMode)
	{
		if (Existing)
		{
			EndAndForget(Hologram);
		}
		return nullptr;
	}
	if (Existing && Existing->IsInBuildMode(BuildMode))
	{
		return Existing;
	}

	const int32 EndHeightSteps = Existing ? Existing->GetEndHeightSteps() : 0;
	if (Existing)
	{
		EndAndForget(Hologram);
	}
	TUniquePtr<FBuildModeSession>& Session = State().Sessions.Add(&Hologram, CreateSession(BuildMode->Kind, *EligibleHologram, BuildMode, EndHeightSteps));
	return Session.Get();
}

void FSessionRegistry::AdoptReceived(AFGHologram& Hologram, TUniquePtr<FBuildModeSession> Session)
{
	if (Find(&Hologram))
	{
		EndAndForget(Hologram);
	}
	State().Sessions.Add(&Hologram, MoveTemp(Session));
}

TUniquePtr<FBuildModeSession> FSessionRegistry::CreateSession(EBuildKind Kind, AFGBuildableHologram& Hologram, const USlopeBuilderBuildMode* BuildMode, int32 EndHeightSteps)
{
	switch (Kind)
	{
	case EBuildKind::SmoothSlope:
		return MakeUnique<FSmoothSlopeSession>(Hologram, BuildMode, EndHeightSteps);
	case EBuildKind::SmoothBridge:
		return MakeUnique<FSmoothBridgeSession>(Hologram, BuildMode, EndHeightSteps);
	case EBuildKind::SmoothTurn:
		return MakeUnique<FSmoothTurnSession>(Hologram, BuildMode, EndHeightSteps);
	default:
		return nullptr;
	}
}

void FSessionRegistry::ForgetDestroyedHolograms()
{
	FRegistryState& RegistryState = State();
	if (RegistryState.LastCleanupFrame == GFrameCounter)
	{
		return;
	}
	RegistryState.LastCleanupFrame = GFrameCounter;
	for (auto Iterator = RegistryState.Sessions.CreateIterator(); Iterator; ++Iterator)
	{
		if (Iterator->Value->IsStale())
		{
			Iterator.RemoveCurrent();
		}
	}
}

void FSessionRegistry::EndAndForget(const AFGHologram& Hologram)
{
	if (TUniquePtr<FBuildModeSession>* Session = State().Sessions.Find(&Hologram))
	{
		(*Session)->End();
	}
	State().Sessions.Remove(&Hologram);
}
