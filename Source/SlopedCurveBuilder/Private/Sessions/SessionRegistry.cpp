#include "Sessions/SessionRegistry.h"
#include "BuildGun/SlopeCurveBuildMode.h"
#include "Choices/BuilderChoices.h"
#include "Hologram/FGBuildableHologram.h"
#include "Pieces/BuildPiece.h"
#include "Sessions/CCurveSession.h"
#include "Sessions/JCurveSession.h"
#include "Sessions/SmoothBridgeSession.h"
#include "Sessions/SmoothSlopeSession.h"
#include "Sessions/SmoothTurnSession.h"

FSessionRegistry::FRegistryState &FSessionRegistry::State()
{
	static FRegistryState RegistryState;
	return RegistryState;
}

FBuildModeSession *FSessionRegistry::Find(const AFGHologram *Hologram)
{
	if (!Hologram)
	{
		return nullptr;
	}
	TUniquePtr<FBuildModeSession> *Session = State().Sessions.Find(Hologram);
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

FBuildModeSession *FSessionRegistry::FindPlayerSession(const AFGHologram *Hologram)
{
	return OnlyPlayerSession(Find(Hologram));
}

FBuildModeSession *FSessionRegistry::SyncPlayerSession(AFGHologram *Hologram)
{
	return OnlyPlayerSession(Hologram ? SyncWithBuildMode(*Hologram) : nullptr);
}

FBuildModeSession *FSessionRegistry::OnlyPlayerSession(FBuildModeSession *Session)
{
	return Session && !Session->WasReceivedFromClient() ? Session : nullptr;
}

FBuildModeSession *FSessionRegistry::SyncWithBuildMode(AFGHologram &Hologram)
{
	ForgetDestroyedHolograms();
	FBuildModeSession *Existing = Find(&Hologram);
	if (Existing && Existing->WasReceivedFromClient())
	{
		return Existing;
	}

	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(&Hologram);
	AFGBuildableHologram *BuildableHologram = Cast<AFGBuildableHologram>(&Hologram);
	if (!Piece || !BuildableHologram || !USlopeCurveBuildMode::IsActiveOn(Hologram))
	{
		EndAndForget(Hologram);
		return nullptr;
	}
	const EBuildShape Shape = FBuilderChoices::Local().ShapeFor(*Piece);
	if (Existing && Existing->GetShape() == Shape)
	{
		return Existing;
	}

	const FSessionCarryOver CarryOver = Existing ? Existing->CarryOver() : FSessionCarryOver();
	EndAndForget(Hologram);
	return State().Sessions.Add(&Hologram, CreateSession(Shape, *BuildableHologram, CarryOver)).Get();
}

void FSessionRegistry::AdoptReceived(AFGHologram &Hologram, TUniquePtr<FBuildModeSession> Session)
{
	EndAndForget(Hologram);
	State().Sessions.Add(&Hologram, MoveTemp(Session));
}

TUniquePtr<FBuildModeSession> FSessionRegistry::CreateSession(EBuildShape Shape, AFGBuildableHologram &Hologram, const FSessionCarryOver &CarryOver)
{
	switch (Shape)
	{
	case EBuildShape::SmoothSlope:
		return MakeUnique<FSmoothSlopeSession>(Hologram, CarryOver);
	case EBuildShape::SmoothBridge:
		return MakeUnique<FSmoothBridgeSession>(Hologram, CarryOver);
	case EBuildShape::SmoothTurn:
		return MakeUnique<FSmoothTurnSession>(Hologram, CarryOver);
	case EBuildShape::JCurve:
		return MakeUnique<FJCurveSession>(Hologram, CarryOver);
	case EBuildShape::CCurve:
		return MakeUnique<FCCurveSession>(Hologram, CarryOver);
	default:
		return nullptr;
	}
}

void FSessionRegistry::ForgetDestroyedHolograms()
{
	FRegistryState &RegistryState = State();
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

void FSessionRegistry::EndAndForget(const AFGHologram &Hologram)
{
	if (FBuildModeSession *Session = Find(&Hologram))
	{
		Session->End();
		State().Sessions.Remove(&Hologram);
	}
}
