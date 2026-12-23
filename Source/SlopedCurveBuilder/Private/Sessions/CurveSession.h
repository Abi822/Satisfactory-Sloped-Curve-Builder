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
	virtual bool WantsWidthAlongPath() const override;
	virtual FTransform StartPieceTransform(const FCurveRequest &Request) const override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	int32 ExitSideFor(EStartPose Pose) const;
	void AimEndAbove(FCurveRequest &Request) const;
	void AimEndBeside(FCurveRequest &Request) const;
	void AimArch(FCurveRequest &Request) const;
	int32 ReachTowardAim(const FCurveRequest &Request) const;
	double ClimbOf(const FCurveRequest &Request, int32 Steps) const;
	int32 FewestEndSteps(const FCurveRequest &Request, bool bClimbs) const;
	void AddEndRows(TArray<FKeyPanelRow> &OutRows) const;
	double BendMetres() const;
	static int32 FittingReach(const FCurveRequest &Request, int32 ReachInPieces);
	static const TCHAR *DescribeDirection(const FCurveRequest &Request);

	int32 WheelSteps = 0;
	EStartPose WheelStepsPose = EStartPose::Flat;
};
