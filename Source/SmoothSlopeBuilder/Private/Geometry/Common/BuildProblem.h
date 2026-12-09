#pragma once

#include "CoreMinimal.h"

enum class EBuildProblem : uint8
{
	None,
	TooSteep,
	RampTooSharp,
	RampSlopesWrongWay,
	BridgeStartNotAimed,
	BridgeEndNotAimed,
	BridgeTooSharp,
	BridgeBendNotLevel,
	TurnTooTight,
	CurveTooShort,
	SidewaysCurveTooShort,
	ArchTooNarrow,
	RequestNotValid,
};
