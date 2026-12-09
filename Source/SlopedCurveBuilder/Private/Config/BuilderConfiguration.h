#pragma once

#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"
#include "BuilderConfiguration.generated.h"

struct FBuilderConfigEntry;

UCLASS()
class UBuilderConfiguration : public UModConfiguration
{
	GENERATED_BODY()

public:
	UBuilderConfiguration();

	static FConfigId Id();
	void DescribeSettings();

private:
	UConfigPropertySection *SectionFor(const TCHAR *Section);
	static void ListDownward(UConfigPropertySection &Section, const FText &Header);
	UConfigProperty *MakeProperty(UObject &Outer, const FBuilderConfigEntry &Entry) const;
};
