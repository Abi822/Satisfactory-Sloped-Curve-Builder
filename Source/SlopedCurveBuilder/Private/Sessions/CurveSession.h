#pragma once

#include "CoreMinimal.h"
#include "Geometry/Curve/CurvePlanner.h"
#include "Geometry/Curve/CurveRequest.h"
#include "Sessions/PlacedStartSession.h"

class FCurveSession : public TPlacedStartSession<FCurveRequest, FCurvePlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const override;

protected:
	virtual bool BendsBackOver() const = 0;
	virtual FCurveRequest RequestTowardsAim() override;
	virtual EStartPose StartPose() const override;
	virtual bool LaysWidthAlongPath() const override;
	virtual FTransform StartPieceTransform(const FCurveRequest &Request) const override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	void AimReachAlong(FCurveRequest &Request) const;
	void AimEndAbove(FCurveRequest &Request) const;
	void AimEndBeside(FCurveRequest &Request) const;
	void AimArch(FCurveRequest &Request) const;
	int32 FewestEndSteps(const FCurveRequest &Request, bool bClimbs) const;
	void AddEndRows(TArray<FKeyPanelRow> &OutRows) const;
	double BendMetres() const;

	int32 WheelSteps = 0;
	EStartPose WheelStepsPose = EStartPose::Flat;
};
