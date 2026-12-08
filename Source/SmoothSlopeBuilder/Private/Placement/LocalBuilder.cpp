#include "Placement/LocalBuilder.h"

#include "BuildModes/SmoothSlopeBuildMode.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Hologram/FGHologram.h"
#include "Placement/BuilderSettings.h"
#include "Placement/SessionRegistry.h"
#include "Placement/SettingKeys.h"
#include "Placement/SettingsPanel.h"

FBuildModeSession* FLocalBuilder::SyncSession(AFGHologram* Hologram)
{
	const APlayerController* Controller = Hologram ? FSettingKeys::LocalControllerOf(*Hologram) : nullptr;
	if (Controller && USmoothSlopeBuildMode::IsActiveOn(*Hologram))
	{
		FSettingKeys::Local().Poll(*Controller, Hologram->IsHologramLocked(), FBuilderSettings::Local());
	}

	FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Hologram);
	UWorld* World = Hologram ? Hologram->GetWorld() : nullptr;
	if (Session && Controller && World)
	{
		TArray<FSettingRow> Rows;
		Session->AddSettingRows(Rows);
		FSettingsPanel::Local().Show(*World, Rows);
	}
	return Session;
}
