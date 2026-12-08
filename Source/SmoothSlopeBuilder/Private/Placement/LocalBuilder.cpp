#include "Placement/LocalBuilder.h"

#include "BuildModes/SmoothSlopeBuildMode.h"
#include "Diagnostics/LockDiagnostics.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "Placement/BuilderSettings.h"
#include "Placement/BuildPiece.h"
#include "Placement/SessionRegistry.h"
#include "Placement/SettingKeys.h"
#include "Placement/SettingsPanel.h"

FBuildModeSession* FLocalBuilder::SyncSession(AFGHologram* Hologram)
{
	const APlayerController* Controller = Hologram ? FSettingKeys::LocalControllerOf(*Hologram) : nullptr;
	const TOptional<FBuildPiece> Piece = FBuildPiece::BuiltBy(Hologram);
	if (Controller && Piece && USmoothSlopeBuildMode::IsActiveOn(*Hologram))
	{
		FSettingKeys::Local().Poll(*Controller, Hologram->IsHologramLocked(), *Piece, FBuilderSettings::Local());
		FLockDiagnostics::Watch(*Controller, *Hologram);
	}

	FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Hologram);
	if (Session && Controller)
	{
		TArray<FSettingRow> Rows;
		Session->AddSettingRows(Rows);
		FSettingsPanel::Local().Show(*Controller, Rows);
	}
	return Session;
}
