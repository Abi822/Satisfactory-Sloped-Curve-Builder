#pragma once

#include "CoreMinimal.h"
#include "Geometry/SlopeRequest.h"
#include "Geometry/SmoothSlopePlanner.h"
#include "Placement/PlacedStartSession.h"

class FSmoothSlopeSession : public TPlacedStartSession<FSlopeRequest, FSmoothSlopePlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual EBuildKind GetKind() const override { return EBuildKind::SmoothSlope; }
	virtual void AddSettingRows(TArray<FSettingRow>& OutRows) const override;

protected:
	virtual FSlopeRequest RequestTowardsAim() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	bool TryEndOnAimedRamp(FSlopeRequest& Request) const;
};
