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
	ArchEndNotAimed,
	BridgeTooSharp,
	BridgeBendNotLevel,
	TurnTooTight,
	CurveTooShort,
	SidewaysCurveTooShort,
	ArchTooNarrow,
	RequestNotValid,
};
