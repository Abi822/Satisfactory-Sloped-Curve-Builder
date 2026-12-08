#pragma once

#include "CoreMinimal.h"

enum class ESlopeProblem : uint8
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
	JCurveTooShort,
	SidewaysCurveTooShort,
	ArchTooNarrow,
};
