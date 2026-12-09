#pragma once

#include "CoreMinimal.h"
#include "Sessions/CurveSession.h"

class FJCurveSession : public FCurveSession
{
public:
	using FCurveSession::FCurveSession;

	virtual EBuildShape GetShape() const override { return EBuildShape::JCurve; }

protected:
	virtual bool BendsBackOver() const override { return false; }
};
