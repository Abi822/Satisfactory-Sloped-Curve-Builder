#pragma once

#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"
#include "BuilderConfiguration.generated.h"

struct FBuilderConfigEntry;
struct FBuilderConfigSection;

UCLASS()
class UBuilderConfiguration : public UModConfiguration
{
	GENERATED_BODY()

public:
	UBuilderConfiguration();

	static FConfigId Id();
	void DescribeSettings();

private:
	UConfigPropertySection *SectionFor(const FBuilderConfigSection &Section);
	static void ListDownward(UConfigPropertySection &Section, const FText &Header);
	static UConfigProperty *MakeProperty(UObject &Outer, const FBuilderConfigEntry &Entry);
};
