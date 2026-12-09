#pragma once

#include "CoreMinimal.h"
#include "Sessions/CurveSession.h"

class FCCurveSession : public FCurveSession
{
public:
	using FCurveSession::FCurveSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::CCurve; }

protected:
	virtual bool BendsBackOver() const override { return true; }
};
