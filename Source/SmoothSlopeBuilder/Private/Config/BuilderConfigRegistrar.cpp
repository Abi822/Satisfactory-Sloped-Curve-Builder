#include "Config/BuilderConfigRegistrar.h"

#include "Config/BuilderConfiguration.h"
#include "Configuration/ConfigManager.h"
#include "Engine/GameInstance.h"

TWeakObjectPtr<UBuilderConfigRegistrar> UBuilderConfigRegistrar::Active;

void UBuilderConfigRegistrar::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UConfigManager* ConfigManager = Collection.InitializeDependency<UConfigManager>();
	if (!ConfigManager)
	{
		return;
	}
	GetMutableDefault<UBuilderConfiguration>()->DescribeSettings();
	ConfigManager->RegisterModConfiguration(UBuilderConfiguration::StaticClass());
	Active = this;
}

void UBuilderConfigRegistrar::Deinitialize()
{
	if (Active.Get() == this)
	{
		Active.Reset();
	}
	Super::Deinitialize();
}

const UConfigPropertySection* UBuilderConfigRegistrar::CurrentSettings()
{
	const UBuilderConfigRegistrar* Registrar = Active.Get();
	const UConfigManager* ConfigManager = Registrar ? Registrar->GetGameInstance()->GetSubsystem<UConfigManager>() : nullptr;
	return ConfigManager ? ConfigManager->GetConfigurationRootSection(UBuilderConfiguration::Id()) : nullptr;
}
