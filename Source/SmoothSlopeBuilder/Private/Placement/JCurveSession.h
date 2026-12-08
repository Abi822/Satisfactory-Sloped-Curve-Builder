#pragma once

#include "CoreMinimal.h"
#include "Geometry/JCurvePlanner.h"
#include "Geometry/JCurveRequest.h"
#include "Placement/PlacedStartSession.h"

class FJCurveSession : public TPlacedStartSession<FJCurveRequest, FJCurvePlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual EBuildKind GetKind() const override { return EBuildKind::JCurve; }
	virtual void AddSettingRows(TArray<FSettingRow>& OutRows) const override;

protected:
	virtual bool BendsBackOver() const { return false; }
	virtual FJCurveRequest RequestTowardsAim() override;
	virtual EStartPose StartPose() const override;
	virtual FTransform StartPieceTransform() const override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	void AimReachAlong(FJCurveRequest& Request) const;
	void AimEndAbove(FJCurveRequest& Request) const;
	void AimEndBeside(FJCurveRequest& Request) const;
	void AimArch(FJCurveRequest& Request) const;
	void AddEndRows(TArray<FSettingRow>& OutRows) const;
	double BendMetres() const;

	int32 WheelSteps = 0;
	EStartPose WheelStepsPose = EStartPose::Flat;
};
