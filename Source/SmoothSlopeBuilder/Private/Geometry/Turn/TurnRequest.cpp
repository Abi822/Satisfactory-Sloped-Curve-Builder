#include "Geometry/Turn/TurnRequest.h"

#include "Geometry/Common/BuildLimits.h"

bool FTurnRequest::IsWithinLimits() const
{
	return IsStartWithinLimits()
		&& AheadCount >= 1 && AheadCount <= FBuildLimits::MaxTurnSizeInPieces
		&& AsideCount >= 1 && AsideCount <= FBuildLimits::MaxTurnSizeInPieces;
}

bool FTurnRequest::operator==(const FTurnRequest& Other) const
{
	return HasSameStartAs(Other)
		&& bTurnsRight == Other.bTurnsRight
		&& AheadCount == Other.AheadCount
		&& AsideCount == Other.AsideCount;
}

FArchive& operator<<(FArchive& Archive, FTurnRequest& Request)
{
	Request.SerializeStart(Archive);
	Archive << Request.bTurnsRight;
	Archive << Request.AheadCount;
	Archive << Request.AsideCount;
	return Archive;
}
