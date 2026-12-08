#include "Placement/FoundationHologramHooks.h"

#include "BuildModes/SlopeBuildModes.h"
#include "Engine/World.h"
#include "Equipment/FGBuildGunBuild.h"
#include "Hologram/FGFoundationHologram.h"
#include "Patching/NativeHookManager.h"
#include "Placement/ConstructMessage.h"
#include "Placement/FoundationTypes.h"
#include "Placement/SessionRegistry.h"
#include "SmoothSlopeBuilderModule.h"

void FFoundationHologramHooks::Install()
{
	AFGFoundationHologram* SampleHologram = GetMutableDefault<AFGFoundationHologram>();

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGFoundationHologram::GetSupportedBuildModes_Implementation, SampleHologram,
		[](const AFGFoundationHologram* Self, TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& OutModes)
		{
			if (FFoundationTypes::IsEligibleHologram(Self))
			{
				for (const TSubclassOf<USlopeBuilderBuildMode>& BuildMode : USlopeBuilderBuildMode::All())
				{
					OutModes.AddUnique(BuildMode.Get());
				}
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGFoundationHologram::TrySnapToActor, SampleHologram,
		[](auto& Scope, AFGFoundationHologram* Self, const FHitResult& Hit)
		{
			FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Self);
			if (Session && Session->PlaceHologram(Hit))
			{
				Scope.Override(true);
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGFoundationHologram::SetHologramLocationAndRotation, SampleHologram,
		[](auto& Scope, AFGFoundationHologram* Self, const FHitResult& Hit)
		{
			FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Self);
			if (Session && Session->PlaceHologram(Hit))
			{
				Scope.Cancel();
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGBuildableHologram::PostHologramPlacement, SampleHologram,
		[](AFGBuildableHologram* Self, const FHitResult& Hit, bool bCallForChildren)
		{
			if (FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Self))
			{
				Session->RefreshPreview(Hit);
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGBuildableHologram::DoMultiStepPlacement, SampleHologram,
		[](auto& Scope, AFGBuildableHologram* Self, bool bIsInputFromARelease)
		{
			if (FBuildModeSession* Session = FSessionRegistry::SyncPlayerSession(Self))
			{
				Scope.Override(Session->HandlePrimaryClick());
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(UFGBuildGunStateBuild::SecondaryFire_Implementation, GetMutableDefault<UFGBuildGunStateBuild>(),
		[](auto& Scope, UFGBuildGunStateBuild* Self)
		{
			FBuildModeSession* Session = Self ? FSessionRegistry::FindPlayerSession(Self->GetHologram()) : nullptr;
			if (Session && Session->HandleSecondaryClick())
			{
				Scope.Cancel();
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGBuildableHologram::ScrollRotate, SampleHologram,
		[](auto& Scope, AFGBuildableHologram* Self, int32 Delta, int32 Step)
		{
			FBuildModeSession* Session = FSessionRegistry::FindPlayerSession(Self);
			if (Session && Session->HandleScroll(Delta))
			{
				Scope.Cancel();
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGHologram::GetBaseCostMultiplier, SampleHologram,
		[](auto& Scope, const AFGHologram* Self)
		{
			if (FBuildModeSession* Session = FSessionRegistry::Find(Self))
			{
				Scope.Override(Session->GetCostMultiplier());
			}
		});

	SUBSCRIBE_METHOD_AFTER(AFGHologram::ValidatePlacementAndCost,
		[](AFGHologram* Self, UFGInventoryComponent* Inventory)
		{
			if (FBuildModeSession* Session = FSessionRegistry::Find(Self))
			{
				Session->UpdatePlacementMessages();
			}
		});

	SUBSCRIBE_METHOD_VIRTUAL(AFGBuildableHologram::Construct, SampleHologram,
		[](auto& Scope, AFGBuildableHologram* Self, TArray<AActor*>& OutChildren, FNetConstructionID ConstructionId)
		{
			FBuildModeSession* Session = FSessionRegistry::Find(Self);
			if (!Session || !Session->IsBuildRequested())
			{
				return;
			}
			const UWorld* World = Self->GetWorld();
			if (!World || World->GetNetMode() == NM_Client)
			{
				Scope.Override(nullptr);
				return;
			}
			Scope.Override(Session->Construct(OutChildren, ConstructionId));
		});

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGHologram::SerializeConstructMessage, SampleHologram,
		[](AFGHologram* Self, FArchive& Archive, FNetConstructionID ConstructionId)
		{
			if (Self && Self->IsA<AFGFoundationHologram>())
			{
				FConstructMessage::Serialize(Archive, *Self);
			}
		});

	UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Smooth Slope Builder: Smooth Slope, Smooth Turn and Smooth Bridge build modes added to foundations"));
}
