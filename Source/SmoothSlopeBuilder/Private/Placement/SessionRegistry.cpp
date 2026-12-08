#include "Placement/SessionRegistry.h"

#include "BuildModes/SmoothSlopeBuildMode.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/BuilderSettings.h"
#include "Placement/BuildPiece.h"
#include "Placement/CCurveSession.h"
#include "Placement/JCurveSession.h"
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

	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(&Hologram);
	AFGBuildableHologram* EligibleHologram = Piece ? Cast<AFGBuildableHologram>(&Hologram) : nullptr;
	if (!EligibleHologram || !USmoothSlopeBuildMode::IsActiveOn(Hologram))
	{
		if (Existing)
		{
			EndAndForget(Hologram);
		}
		return nullptr;
	}
	const EBuildKind Shape = FBuilderSettings::Local().ShapeFor(*Piece);
	if (Existing && Existing->GetKind() == Shape)
	{
		return Existing;
	}

	const FSessionCarryOver CarryOver = Existing ? Existing->CarryOver() : FSessionCarryOver();
	if (Existing)
	{
		EndAndForget(Hologram);
	}
	TUniquePtr<FBuildModeSession>& Session = State().Sessions.Add(&Hologram, CreateSession(Shape, *EligibleHologram, CarryOver));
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

TUniquePtr<FBuildModeSession> FSessionRegistry::CreateSession(EBuildKind Kind, AFGBuildableHologram& Hologram, const FSessionCarryOver& CarryOver)
{
	switch (Kind)
	{
	case EBuildKind::SmoothSlope:
		return MakeUnique<FSmoothSlopeSession>(Hologram, CarryOver);
	case EBuildKind::SmoothBridge:
		return MakeUnique<FSmoothBridgeSession>(Hologram, CarryOver);
	case EBuildKind::SmoothTurn:
		return MakeUnique<FSmoothTurnSession>(Hologram, CarryOver);
	case EBuildKind::JCurve:
		return MakeUnique<FJCurveSession>(Hologram, CarryOver);
	case EBuildKind::CCurve:
		return MakeUnique<FCCurveSession>(Hologram, CarryOver);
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
