#pragma once

#include "CoreMinimal.h"
#include "Sessions/BuildModeSession.h"

template <typename RequestType, typename PlannerType>
class TPlannedBuildModeSession : public FBuildModeSession
{
public:
	using FBuildModeSession::FBuildModeSession;

	virtual void SerializeRequest(FArchive &Archive) override
	{
		Archive << PlannedRequest;
		bool bWidthAlongPath = Piece.LiesWidthAlongPath();
		Archive << bWidthAlongPath;
		if (Archive.IsLoading())
		{
			LayPieceWidthAlongPath(bWidthAlongPath);
			PlannedRequest.PieceSize = Piece.GetSize();
		}
	}

protected:
	virtual bool IsRequestWithinLimits() const override
	{
		return PlannedRequest.IsWithinLimits();
	}

	virtual FBuildPlan PlanRequest() const override
	{
		return PlannerType::Plan(PlannedRequest);
	}

	bool UpdatePlan(const RequestType &Request)
	{
		if (bHasPlannedRequest && PlannedRequest == Request)
		{
			return false;
		}
		PlannedRequest = Request;
		bHasPlannedRequest = true;
		Plan = PlannerType::Plan(PlannedRequest);
		return true;
	}

	RequestType PlannedRequest;
};
