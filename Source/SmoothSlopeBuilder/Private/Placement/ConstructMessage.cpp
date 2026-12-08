#include "Placement/ConstructMessage.h"

#include "Hologram/FGBuildableHologram.h"
#include "Placement/BuildPiece.h"
#include "Placement/SessionRegistry.h"

void FConstructMessage::Serialize(FArchive& Archive, AFGHologram& Hologram)
{
	if (Archive.IsLoading())
	{
		Read(Archive, Hologram);
	}
	else
	{
		Write(Archive, Hologram);
	}
}

void FConstructMessage::Write(FArchive& Archive, const AFGHologram& Hologram)
{
	FBuildModeSession* Session = FSessionRegistry::Find(&Hologram);
	const EBuildKind Kind = Session && Session->IsBuildRequested() ? Session->GetKind() : EBuildKind::None;
	uint8 KindByte = static_cast<uint8>(Kind);
	Archive << KindByte;
	if (Kind != EBuildKind::None)
	{
		Session->SerializeRequest(Archive);
	}
}

void FConstructMessage::Read(FArchive& Archive, AFGHologram& Hologram)
{
	uint8 KindByte = 0;
	Archive << KindByte;
	const EBuildKind Kind = static_cast<EBuildKind>(KindByte);
	AFGBuildableHologram* BuildableHologram = Cast<AFGBuildableHologram>(&Hologram);
	if (Kind == EBuildKind::None || !BuildableHologram)
	{
		return;
	}
	TUniquePtr<FBuildModeSession> Session = FSessionRegistry::CreateSession(Kind, *BuildableHologram, FSessionCarryOver());
	if (!Session)
	{
		return;
	}
	Session->AcceptReceivedRequest(Archive);
	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(&Hologram);
	if (Piece && Piece->SupportsShape(Kind))
	{
		FSessionRegistry::AdoptReceived(Hologram, MoveTemp(Session));
	}
}
