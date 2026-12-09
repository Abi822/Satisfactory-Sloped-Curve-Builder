#pragma once

#include "CoreMinimal.h"
#include "Geometry/Turn/SmoothTurnPlanner.h"
#include "Geometry/Turn/TurnRequest.h"
#include "Sessions/PlacedStartSession.h"

class FSmoothTurnSession : public TPlacedStartSession<FTurnRequest, FSmoothTurnPlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::SmoothTurn; }

protected:
	virtual FTurnRequest RequestTowardsAim() override;
	virtual FString DescribeBuild() const override;
};
