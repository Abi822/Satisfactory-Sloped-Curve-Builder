#include "Geometry/Turn/TurnRequest.h"
#include "Geometry/Common/BuildLimits.h"

bool FTurnRequest::IsWithinLimits() const
{
	return IsStartWithinLimits() && FBuildLimits::IsCountWithin(AheadCount, FBuildLimits::MaxTurnSizeInPieces) && FBuildLimits::IsCountWithin(AsideCount, FBuildLimits::MaxTurnSizeInPieces);
}

bool FTurnRequest::operator==(const FTurnRequest &Other) const
{
	return HasSameStartAs(Other) && bTurnsRight == Other.bTurnsRight && AheadCount == Other.AheadCount && AsideCount == Other.AsideCount;
}

FArchive &operator<<(FArchive &Archive, FTurnRequest &Request)
{
	Request.SerializeStart(Archive);
	Archive << Request.bTurnsRight;
	Archive << Request.AheadCount;
	Archive << Request.AsideCount;
	return Archive;
}
