#include "Hooks/HologramHooks.h"
#include "BuildGun/SlopeCurveBuildMode.h"
#include "Engine/World.h"
#include "Equipment/FGBuildGunBuild.h"
#include "Hologram/FGFoundationHologram.h"
#include "Hologram/FGPillarHologram.h"
#include "Hologram/FGWallHologram.h"
#include "Hooks/ConstructMessage.h"
#include "Hooks/HologramAccess.h"
#include "Patching/NativeHookManager.h"
#include "Pieces/BuildPiece.h"
#include "Sessions/LocalBuilder.h"
#include "Sessions/SessionRegistry.h"
#include "SlopedCurveBuilderModule.h"

namespace HologramPlacementHooks
{
	template <typename HologramType>
	FBuildModeSession *LocalSessionOf(AFGHologram *Hologram)
	{
		return Hologram->IsA(HologramType::StaticClass()) ? FLocalBuilder::SyncSession(Hologram) : nullptr;
	}

	template <typename HologramType>
	void InstallFor(HologramType *SampleHologram)
	{
		SUBSCRIBE_METHOD_VIRTUAL_AFTER(HologramType::GetSupportedBuildModes_Implementation, SampleHologram,
									   [](const auto *Self, TArray<TSubclassOf<UFGBuildGunModeDescriptor>> &OutModes)
									   {
										   if (Self->IsA(HologramType::StaticClass()) && FBuildPiece::BuiltBy(Self))
										   {
											   OutModes.AddUnique(USlopeCurveBuildMode::StaticClass());
										   }
									   });

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::TrySnapToActor, SampleHologram,
								 [](auto &Scope, auto *Self, const FHitResult &Hit)
								 {
									 FBuildModeSession *Session = LocalSessionOf<HologramType>(Self);
									 if (!Session)
									 {
										 return;
									 }
									 if (Session->WantsVanillaSnap())
									 {
										 const bool bVanillaSnapped = Scope(Self, Hit);
										 Session->RememberVanillaSnap(bVanillaSnapped, Self->GetActorTransform());
									 }
									 if (Session->PlaceHologram(Hit))
									 {
										 Scope.Override(true);
									 }
								 });

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::SetHologramLocationAndRotation, SampleHologram,
								 [](auto &Scope, auto *Self, const FHitResult &Hit)
								 {
									 FBuildModeSession *Session = LocalSessionOf<HologramType>(Self);
									 if (Session && Session->PlaceHologram(Hit))
									 {
										 Scope.Cancel();
									 }
								 });

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::DoMultiStepPlacement, SampleHologram,
								 [](auto &Scope, auto *Self, bool bIsInputFromARelease)
								 {
									 if (FBuildModeSession *Session = LocalSessionOf<HologramType>(Self))
									 {
										 Scope.Override(Session->HandlePrimaryClick());
									 }
								 });

		SUBSCRIBE_METHOD_VIRTUAL(HologramType::ScrollRotate, SampleHologram,
								 [](auto &Scope, auto *Self, int32 Delta, int32 Step)
								 {
									 FBuildModeSession *Session = Self->IsA(HologramType::StaticClass()) ? FSessionRegistry::FindPlayerSession(Self) : nullptr;
									 if (Session && Session->HandleScroll(Delta))
									 {
										 Scope.Cancel();
									 }
								 });
	}

	void InstallUpgradeGuardFor(AFGWallHologram *SampleWall)
	{
		SUBSCRIBE_METHOD_VIRTUAL(AFGWallHologram::TryUpgrade, SampleWall,
								 [](auto &Scope, AFGWallHologram *Self, const FHitResult &Hit)
								 {
									 if (LocalSessionOf<AFGWallHologram>(Self))
									 {
										 FWallHologramAccess::ForgetUpgradeTarget(*Self);
										 Scope.Override(false);
									 }
								 });
	}
}

void FHologramHooks::Install()
{
	InstallPlacement();
	InstallInput();
	InstallCost();
	InstallConstruction();
	UE_LOG(LogSlopedCurveBuilder, Log, TEXT("Sloped Curve Builder: Slope Curve build mode added to foundations, pillars and walls"));
}

void FHologramHooks::InstallPlacement()
{
	AFGFoundationHologram *SampleHologram = GetMutableDefault<AFGFoundationHologram>();
	AFGWallHologram *SampleWall = GetMutableDefault<AFGWallHologram>();
	HologramPlacementHooks::InstallFor(SampleHologram);
	HologramPlacementHooks::InstallFor(GetMutableDefault<AFGPillarHologram>());
	HologramPlacementHooks::InstallFor(SampleWall);
	HologramPlacementHooks::InstallUpgradeGuardFor(SampleWall);

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGBuildableHologram::PostHologramPlacement, SampleHologram,
								   [](AFGBuildableHologram *Self, const FHitResult &Hit, bool bCallForChildren)
								   {
									   if (FBuildModeSession *Session = FLocalBuilder::SyncSession(Self))
									   {
										   Session->RefreshPreview(Hit);
									   }
								   });
}

void FHologramHooks::InstallInput()
{
	SUBSCRIBE_METHOD_VIRTUAL(UFGBuildGunStateBuild::SecondaryFire_Implementation, GetMutableDefault<UFGBuildGunStateBuild>(),
							 [](auto &Scope, UFGBuildGunStateBuild *Self)
							 {
								 FBuildModeSession *Session = Self ? FSessionRegistry::FindPlayerSession(Self->GetHologram()) : nullptr;
								 if (Session && Session->HandleSecondaryClick())
								 {
									 Scope.Cancel();
								 }
							 });
}

void FHologramHooks::InstallCost()
{
	AFGFoundationHologram *SampleHologram = GetMutableDefault<AFGFoundationHologram>();
	SUBSCRIBE_METHOD_VIRTUAL(AFGHologram::GetBaseCostMultiplier, SampleHologram,
							 [](auto &Scope, const AFGHologram *Self)
							 {
								 if (FBuildModeSession *Session = FSessionRegistry::Find(Self))
								 {
									 Scope.Override(Session->GetCostMultiplier());
								 }
							 });

	SUBSCRIBE_METHOD_AFTER(AFGHologram::ValidatePlacementAndCost,
						   [](AFGHologram *Self, UFGInventoryComponent *Inventory)
						   {
							   if (FBuildModeSession *Session = FSessionRegistry::Find(Self))
							   {
								   Session->UpdatePlacementMessages();
							   }
						   });
}

void FHologramHooks::InstallConstruction()
{
	AFGFoundationHologram *SampleHologram = GetMutableDefault<AFGFoundationHologram>();
	SUBSCRIBE_METHOD_VIRTUAL(AFGBuildableHologram::Construct, SampleHologram,
							 [](auto &Scope, AFGBuildableHologram *Self, TArray<AActor *> &OutChildren, FNetConstructionID ConstructionId)
							 {
								 FBuildModeSession *Session = FSessionRegistry::Find(Self);
								 if (!Session || !Session->IsBuildRequested())
								 {
									 return;
								 }
								 const UWorld *World = Self->GetWorld();
								 const bool bIsServer = World && World->GetNetMode() != NM_Client;
								 Scope.Override(bIsServer ? Session->Construct(OutChildren, ConstructionId) : nullptr);
							 });

	SUBSCRIBE_METHOD_VIRTUAL_AFTER(AFGHologram::SerializeConstructMessage, SampleHologram,
								   [](AFGHologram *Self, FArchive &Archive, FNetConstructionID ConstructionId)
								   {
									   if (Self && FConstructMessage::IsCarriedBy(*Self))
									   {
										   FConstructMessage::Serialize(Archive, *Self);
									   }
								   });
}
