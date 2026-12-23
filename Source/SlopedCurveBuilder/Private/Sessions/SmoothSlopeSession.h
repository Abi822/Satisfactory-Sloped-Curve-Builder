#pragma once

#include "CoreMinimal.h"
#include "Geometry/Slope/SlopeRequest.h"
#include "Geometry/Slope/SmoothSlopePlanner.h"
#include "Pieces/AimedSupport.h"
#include "Sessions/PlacedStartSession.h"

class FSmoothSlopeSession : public TPlacedStartSession<FSlopeRequest, FSmoothSlopePlanner>
{
public:
	using TPlacedStartSession::TPlacedStartSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::SmoothSlope; }
	virtual void AddKeyPanelRows(TArray<FKeyPanelRow> &OutRows) const override;

protected:
	virtual FSlopeRequest RequestTowardsAim() override;
	virtual void ScrollWhileChoosingEnd(int32 Delta) override;
	virtual FString DescribeBuild() const override;

private:
	void RememberAimedRamp();
	bool TryEndOnAimedRamp(FSlopeRequest &Request) const;
	bool IsRampOnALane(double RampAcross, const FVector &Right) const;

	TOptional<FAimedSupport> AimedRamp;
};
