#include "Placement/SmoothSlopeSession.h"

#include "BuildModes/PlacementProblems.h"
#include "BuildModes/SlopeBuildModes.h"
#include "Geometry/LevelDirections.h"
#include "Geometry/Rounding.h"
#include "Geometry/SlopeLanes.h"
#include "Geometry/SlopeLimits.h"
#include "Hologram/FGBuildableHologram.h"
#include "Placement/AimedFoundation.h"
#include "Placement/HologramAccess.h"

FSmoothSlopeSession::FSmoothSlopeSession(AFGBuildableHologram& InHologram, const USlopeBuilderBuildMode* InBuildMode, int32 InEndHeightSteps)
	: TPlannedBuildModeSession(InHologram, InBuildMode, InEndHeightSteps)
	, LaneCount(InBuildMode ? InBuildMode->LaneCount : 1)
{
}

bool FSmoothSlopeSession::PinHologramForCurrentStep()
{
	if (Step == ESessionStep::ChoosingStart)
	{
		return false;
	}
	UpdatePlan(RequestTowardsAim());
	PinHologramAt(StartTransform);
	return true;
}

FSlopeRequest FSmoothSlopeSession::RequestTowardsAim()
{
	const FVector StartPivot = StartTransform.GetLocation();
	const double StartYaw = StartTransform.Rotator().Yaw;
	const FVector LevelChord(AimPoint.X - StartPivot.X, AimPoint.Y - StartPivot.Y, 0.0);
	const FLevelDirections::FFourDirections Sides = FLevelDirections::GridAround(StartYaw);
	const int32 ExitSide = FLevelDirections::IndexOfMostAligned(Sides, LevelChord);
	const double AimDistance = FVector::DotProduct(Sides[ExitSide], LevelChord);

	FSlopeRequest Request;
	Request.StartPivot = StartPivot;
	Request.YawDegrees = StartYaw;
	Request.ExitSide = ExitSide;
	Request.LaneCount = LaneCount;
	Request.Foundation = Foundation;

	FSlopeRequest OntoRamp = Request;
	if (TryEndOnAimedRamp(OntoRamp) && OntoRamp.IsWithinLimits())
	{
		return OntoRamp;
	}

	const AFGBuildableHologram* Owner = GetHologram();
	if (Owner && FHologramAccess::IsSnapKeyHeld(*Owner))
	{
		const double StartTop = StartPivot.Z + 0.5 * Foundation.Height;
		const int32 AimedSteps = FMath::RoundToInt((StartTop - AimPoint.Z) / FSlopeLimits::EndHeightStep);
		EndHeightSteps = FMath::Clamp(AimedSteps, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
	}
	const int32 ShortestLength = EndHeightSteps != 0 ? FSlopeLimits::MinTiltedLengthInFoundations : 1;
	const int32 AimedLength = FMath::RoundToInt(AimDistance / Foundation.Size);
	Request.LengthInFoundations = FMath::Clamp(AimedLength, ShortestLength, FSlopeLimits::MaxLengthInFoundations);
	Request.EndDrop = EndHeightSteps * FSlopeLimits::EndHeightStep;
	return Request;
}

bool FSmoothSlopeSession::TryEndOnAimedRamp(FSlopeRequest& Request) const
{
	if (!LastHit.bBlockingHit || LastHit.ImpactNormal.Z < 0.5)
	{
		return false;
	}
	const AFGBuildableHologram* Owner = GetHologram();
	const TOptional<FAimedFoundation> Ramp = FAimedFoundation::FromHit(Owner ? Owner->GetWorld() : nullptr, LastHit);
	if (!Ramp || !Ramp->IsRamp())
	{
		return false;
	}

	const FVector Direction = Request.Direction();
	const FVector Right = FLevelDirections::RightOf(Direction);
	const FVector Normal = FVector(LastHit.ImpactNormal).GetSafeNormal();
	if (FMath::Abs(FVector::DotProduct(Normal, Right)) > 0.01)
	{
		return false;
	}

	const FVector& StartPivot = Request.StartPivot;
	const FVector ToRamp = Ramp->GetLocation() - StartPivot;
	const double RampAcross = FVector::DotProduct(ToRamp, Right);
	const bool bRampIsOnALane = FSlopeLanes::Offsets(LaneCount, Foundation.Size).ContainsByPredicate(
		[RampAcross](double LaneOffset) { return FMath::Abs(RampAcross - LaneOffset) <= 50.0; });
	if (!bRampIsOnALane)
	{
		return false;
	}

	const double Tilt = Ramp->RampTopTilt(Direction);
	if (FMath::Abs(Tilt) < FMath::DegreesToRadians(1.0))
	{
		return false;
	}
	const double EdgeDistance = FVector::DotProduct(ToRamp, Direction) - 0.5 * Ramp->SizeAlong(Direction);
	if (EdgeDistance < 1.5 * Foundation.Size - 1.0)
	{
		return false;
	}

	const double AimDistance = FVector::DotProduct(AimPoint - StartPivot, Direction);
	const double EdgeTop = AimPoint.Z - FMath::Tan(Tilt) * (EdgeDistance - AimDistance);
	Request.bEndsOnRamp = true;
	Request.RampEdgeDistance = FRounding::ToTenths(EdgeDistance);
	Request.RampTiltDegrees = FRounding::ToThousandths(FMath::RadiansToDegrees(Tilt));
	Request.EndDrop = FRounding::ToTenths(StartPivot.Z + 0.5 * Foundation.Height - EdgeTop);
	Request.LengthInFoundations = FMath::RoundToInt(EdgeDistance / Foundation.Size + 0.5);
	return true;
}

void FSmoothSlopeSession::CollectPreview(TArray<FTransform>& OutWorldTransforms)
{
	if (Step == ESessionStep::ChoosingStart && !IsBuildRequested())
	{
		CollectLanesBesideStart(OutWorldTransforms);
		return;
	}
	for (const FPlannedFoundation& PlannedFoundation : Plan.Foundations)
	{
		if (!PlannedFoundation.bIsStartFoundation)
		{
			OutWorldTransforms.Add(PlannedFoundation.Transform);
		}
	}
}

void FSmoothSlopeSession::CollectLanesBesideStart(TArray<FTransform>& OutWorldTransforms) const
{
	const AFGBuildableHologram* Owner = GetHologram();
	if (!Owner || LaneCount <= 1)
	{
		return;
	}
	const FTransform HologramTransform = Owner->GetActorTransform();
	const double Yaw = HologramTransform.Rotator().Yaw;
	FVector ViewDirection = FLevelDirections::LevelPart(LastHit.TraceEnd - LastHit.TraceStart);
	if (ViewDirection.IsZero())
	{
		ViewDirection = FLevelDirections::FromYaw(Yaw);
	}
	const FLevelDirections::FFourDirections Sides = FLevelDirections::GridAround(Yaw);
	const FVector Right = FLevelDirections::RightOf(Sides[FLevelDirections::IndexOfMostAligned(Sides, ViewDirection)]);
	for (const double LaneOffset : FSlopeLanes::Offsets(LaneCount, Foundation.Size))
	{
		if (!FMath::IsNearlyZero(LaneOffset))
		{
			OutWorldTransforms.Add(FTransform(HologramTransform.GetRotation(), HologramTransform.GetLocation() + Right * LaneOffset));
		}
	}
}

bool FSmoothSlopeSession::TryChooseStart()
{
	AFGBuildableHologram* Owner = GetHologram();
	if (!Owner || !Owner->CanConstruct())
	{
		return false;
	}
	const FTransform HologramTransform = Owner->GetActorTransform();
	ReturnToStart();
	StartTransform = FTransform(FRotator(0.0, HologramTransform.Rotator().Yaw, 0.0), HologramTransform.GetLocation());
	if (Owner->IsHologramLocked())
	{
		Owner->LockHologramPosition(false);
	}
	return true;
}

void FSmoothSlopeSession::ScrollWhileChoosingEnd(int32 Delta)
{
	const int32 StepChange = Delta > 0 ? -1 : 1;
	EndHeightSteps = FMath::Clamp(EndHeightSteps + StepChange, -FSlopeLimits::MaxEndHeightSteps, FSlopeLimits::MaxEndHeightSteps);
}

void FSmoothSlopeSession::ApplyPlacementMessages()
{
	AFGBuildableHologram* Owner = GetHologram();
	if (!Owner || !ShowsWholePlan())
	{
		return;
	}
	const TSubclassOf<UFGConstructDisqualifier> Problem = FPlacementProblems::DisqualifierFor(Plan.Problem);
	if (!Problem)
	{
		return;
	}
	TArray<TSubclassOf<UFGConstructDisqualifier>> ShownProblems;
	Owner->GetConstructDisqualifiers(ShownProblems);
	if (ShownProblems.Contains(Problem))
	{
		return;
	}
	Owner->AddConstructDisqualifier(Problem);
	Owner->SetPlacementMaterialState(EHologramMaterialState::HMS_ERROR);
}

FString FSmoothSlopeSession::DescribeBuild() const
{
	const FShapeSummary& Shape = Plan.Summary;
	const FString EndDescription = PlannedRequest.bEndsOnRamp
		? FString::Printf(TEXT("onto a %.2f deg ramp %.0f cm along"), PlannedRequest.RampTiltDegrees, PlannedRequest.RampEdgeDistance)
		: FString::Printf(TEXT("length %d"), PlannedRequest.LengthInFoundations);
	return FString::Printf(
		TEXT("Smooth Slope: built %d foundations of %s (%s, drop %.0f cm, %d wide; %d tilted: %d/%d/%d, largest step %.3f deg, steepest %.3f deg, spare %.0f cm)"),
		Plan.Foundations.Num(), *BuildClassName(), *EndDescription, PlannedRequest.EndDrop, PlannedRequest.LaneCount,
		Shape.TiltedCount, Shape.EaseInSteps, Shape.MiddleCount, Shape.EaseOutSteps,
		Shape.LargestStepDegrees, Shape.PeakTiltDegrees, Shape.HiddenSpare);
}
