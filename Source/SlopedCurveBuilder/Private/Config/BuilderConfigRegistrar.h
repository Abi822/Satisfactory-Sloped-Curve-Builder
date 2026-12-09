#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BuilderConfigRegistrar.generated.h"

class UConfigPropertySection;

UCLASS()
class UBuilderConfigRegistrar : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const UConfigPropertySection *CurrentSettings();

	virtual void Initialize(FSubsystemCollectionBase &Collection) override;
	virtual void Deinitialize() override;

private:
	static TWeakObjectPtr<UBuilderConfigRegistrar> Active;
};
