#pragma once

#include "CoreMinimal.h"
#include "Geometry/SmoothTurnPlanner.h"
#include "Geometry/TurnRequest.h"
#include "Placement/PlacedStartSession.h"

class FSmoothTurnSession : public TPlacedStartSession<FTurnRequest, FSmoothTurnPlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual EBuildKind GetKind() const override { return EBuildKind::SmoothTurn; }

protected:
	virtual FTurnRequest RequestTowardsAim() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override {}
	virtual FString DescribeBuild() const override;
};
