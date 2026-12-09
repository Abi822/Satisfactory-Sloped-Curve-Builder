#include "Hooks/ConstructMessage.h"
#include "Hologram/FGBuildableHologram.h"
#include "Hologram/FGFoundationHologram.h"
#include "Hologram/FGPillarHologram.h"
#include "Hologram/FGWallHologram.h"
#include "Pieces/BuildPiece.h"
#include "Sessions/SessionRegistry.h"

bool FConstructMessage::IsCarriedBy(const AFGHologram& Hologram)
{
	return Hologram.IsA<AFGFoundationHologram>() || Hologram.IsA<AFGPillarHologram>() || Hologram.IsA<AFGWallHologram>();
}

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
	const EBuildShape Shape = Session && Session->IsBuildRequested() ? Session->GetShape() : EBuildShape::None;
	uint8 ShapeByte = static_cast<uint8>(Shape);
	Archive << ShapeByte;
	if (Shape != EBuildShape::None)
	{
		Session->SerializeRequest(Archive);
	}
}

void FConstructMessage::Read(FArchive& Archive, AFGHologram& Hologram)
{
	uint8 ShapeByte = 0;
	Archive << ShapeByte;
	const EBuildShape Shape = static_cast<EBuildShape>(ShapeByte);
	AFGBuildableHologram* BuildableHologram = Cast<AFGBuildableHologram>(&Hologram);
	if (Shape == EBuildShape::None || !BuildableHologram)
	{
		return;
	}
	TUniquePtr<FBuildModeSession> Session = FSessionRegistry::CreateSession(Shape, *BuildableHologram, FSessionCarryOver());
	if (!Session)
	{
		Archive.SetError();
		return;
	}
	Session->AcceptReceivedRequest(Archive);
	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(&Hologram);
	if (Piece && Piece->SupportsShape(Shape))
	{
		FSessionRegistry::AdoptReceived(Hologram, MoveTemp(Session));
	}
}
