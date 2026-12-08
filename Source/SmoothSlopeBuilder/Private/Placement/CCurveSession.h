#pragma once

#include "CoreMinimal.h"
#include "Placement/JCurveSession.h"

class FCCurveSession : public FJCurveSession
{
public:
	using FJCurveSession::FJCurveSession;

	virtual EBuildKind GetKind() const override { return EBuildKind::CCurve; }

protected:
	virtual bool BendsBackOver() const override { return true; }
};
