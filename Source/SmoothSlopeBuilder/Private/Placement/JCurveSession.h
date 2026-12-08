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
	virtual FJCurveRequest RequestTowardsAim() override;
	virtual bool TryChooseStart() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	int32 HeightNudgeSteps = 0;
};
