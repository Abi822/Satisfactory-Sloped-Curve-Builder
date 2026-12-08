#pragma once

#include "CoreMinimal.h"
#include "FGConstructDisqualifier.h"
#include "Geometry/SlopeProblem.h"
#include "PlacementProblems.generated.h"

UCLASS()
class USlopeTooSteepDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	USlopeTooSteepDisqualifier();
};

UCLASS()
class URampTooSharpDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	URampTooSharpDisqualifier();
};

UCLASS()
class URampSlopesWrongWayDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	URampSlopesWrongWayDisqualifier();
};

UCLASS()
class UBridgeStartNotAimedDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UBridgeStartNotAimedDisqualifier();
};

UCLASS()
class UBridgeEndNotAimedDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UBridgeEndNotAimedDisqualifier();
};

UCLASS()
class UBridgeTooSharpDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UBridgeTooSharpDisqualifier();
};

struct FPlacementProblems
{
	static TSubclassOf<UFGConstructDisqualifier> DisqualifierFor(ESlopeProblem Problem);
};
