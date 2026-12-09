#pragma once

#include "CoreMinimal.h"
#include "FGConstructDisqualifier.h"
#include "Geometry/Common/BuildProblem.h"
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
class UArchEndNotAimedDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UArchEndNotAimedDisqualifier();
};

UCLASS()
class UBridgeTooSharpDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UBridgeTooSharpDisqualifier();
};

UCLASS()
class UBridgeBendNotLevelDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UBridgeBendNotLevelDisqualifier();
};

UCLASS()
class UTurnTooTightDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UTurnTooTightDisqualifier();
};

UCLASS()
class UCurveTooShortDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UCurveTooShortDisqualifier();
};

UCLASS()
class USidewaysCurveTooShortDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	USidewaysCurveTooShortDisqualifier();
};

UCLASS()
class UArchTooNarrowDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	UArchTooNarrowDisqualifier();
};

UCLASS()
class URequestNotValidDisqualifier : public UFGConstructDisqualifier
{
	GENERATED_BODY()

public:
	URequestNotValidDisqualifier();
};

struct FPlacementProblems
{
	static TSubclassOf<UFGConstructDisqualifier> DisqualifierFor(EBuildProblem Problem);
};
