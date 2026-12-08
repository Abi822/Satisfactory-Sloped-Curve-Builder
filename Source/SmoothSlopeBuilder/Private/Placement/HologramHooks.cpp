#include "Placement/HologramHooks.h"

#include "BuildModes/SmoothSlopeBuildMode.h"
#include "Engine/World.h"
#include "Equipment/FGBuildGunBuild.h"
#include "Hologram/FGFoundationHologram.h"
#include "Hologram/FGPillarHologram.h"
#include "Patching/NativeHookManager.h"
#include "Placement/ConstructMessage.h"
#include "Placement/BuildPiece.h"
#include "Placement/LocalBuilder.h"
#include "Placement/SessionRegistry.h"
#include "SmoothSlopeBuilderModule.h"

namespace HologramPlacementHooks
{
	template <typename HologramType>
	void InstallFor(HologramType* SampleHologram)
	{
		SUBSCRIBE_METHOD_VIRTUAL_AFTER(HologramType::GetSupportedBuildModes_Implementation, SampleHologram,
			[](const auto* Self, TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& OutModes)
			{
				if (Self->IsA(HologramType::StaticClass()) && FBuildPiece::BuiltBy(Self))
				{
					OutModes.AddUnique(USmoothSlopeBuildMode::StaticClass());
				}
			});

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::TrySnapToActor, SampleHologram,
			[](auto& Scope, auto* Self, const FHitResult& Hit)
			{
				FBuildModeSession* Session = Self->IsA(HologramType::StaticClass()) ? FLocalBuilder::SyncSession(Self) : nullptr;
				if (Session && Session->PlaceHologram(Hit))
				{
					Scope.Override(true);
				}
			});

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::SetHologramLocationAndRotation, SampleHologram,
			[](auto& Scope, auto* Self, const FHitResult& Hit)
			{
				FBuildModeSession* Session = Self->IsA(HologramType::StaticClass()) ? FLocalBuilder::SyncSession(Self) : nullptr;
				if (Session && Session->PlaceHologram(Hit))
				{
					Scope.Cancel();
				}
			});

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::DoMultiStepPlacement, SampleHologram,
			[](auto& Scope, auto* Self, bool bIsInputFromARelease)
			{
				FBuildModeSession* Session = Self->IsA(HologramType::StaticClass()) ? FLocalBuilder::SyncSession(Self) : nullptr;
				if (Session)
				{
					Scope.Override(Session->HandlePrimaryClick());
				}
			});
	}
}

void FHologramHooks::Install()
{
	AFGFoundationHologram* SampleHologram = GetMutableDefault<AFGFoundationHologram>();
	HologramPlacementHooks::InstallFor(SampleHologram);
	HologramPlacementHooks::InstallFor(GetMutableDefault<AFGPillarHologram>());

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGBuildableHologram::PostHologramPlacement, SampleHologram,
		[](AFGBuildableHologram* Self, const FHitResult& Hit, bool bCallForChildren)
		{
			if (FBuildModeSession* Session = FLocalBuilder::SyncSession(Self))
			{
				Session->RefreshPreview(Hit);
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
			if (Self && (Self->IsA<AFGFoundationHologram>() || Self->IsA<AFGPillarHologram>()))
			{
				FConstructMessage::Serialize(Archive, *Self);
			}
		});

	UE_LOG(LogSmoothSlopeBuilder, Log, TEXT("Smooth Slope Builder: Smooth Slope build mode added to foundations and pillars"));
}
