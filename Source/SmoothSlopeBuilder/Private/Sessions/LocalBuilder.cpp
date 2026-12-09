#include "Sessions/LocalBuilder.h"

#include "BuildGun/SmoothSlopeBuildMode.h"
#include "Choices/BuilderChoices.h"
#include "Choices/BuilderKeys.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "KeyPanel/KeyPanel.h"
#include "Pieces/BuildPiece.h"
#include "Sessions/SessionRegistry.h"

FBuildModeSession* FLocalBuilder::SyncSession(AFGHologram* Hologram)
{
	const APlayerController* Controller = Hologram ? ControllerOf(*Hologram) : nullptr;
	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(Hologram);
	if (Controller && Piece && USmoothSlopeBuildMode::IsActiveOn(*Hologram))
	{
		FBuilderKeys::Local().Poll(*Controller, Hologram->IsHologramLocked(), *Piece, FBuilderChoices::Local());
	}

	FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Hologram);
	if (Session && Controller)
	{
		TArray<FKeyPanelRow> Rows;
		Session->AddKeyPanelRows(Rows);
		FKeyPanel::Local().Show(*Controller, Rows);
	}
	return Session;
}

APlayerController* FLocalBuilder::ControllerOf(const AFGHologram& Hologram)
{
	const APawn* Builder = Hologram.GetConstructionInstigator();
	APlayerController* Controller = Builder ? Cast<APlayerController>(Builder->GetController()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}
