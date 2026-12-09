#include "Config/BuilderConfig.h"
#include "Config/BuilderConfigEntries.h"
#include "Config/BuilderConfigRegistrar.h"
#include "Configuration/Properties/ConfigPropertyBool.h"
#include "Configuration/Properties/ConfigPropertyFloat.h"
#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/ConfigPropertyString.h"

FKey FBuilderConfig::ShapeKey() { return KeyOf(FBuilderConfigEntries::ShapeKey()); }
FKey FBuilderConfig::WiderKey() { return KeyOf(FBuilderConfigEntries::WiderKey()); }
FKey FBuilderConfig::NarrowerKey() { return KeyOf(FBuilderConfigEntries::NarrowerKey()); }
FKey FBuilderConfig::BendKey() { return KeyOf(FBuilderConfigEntries::BendKey()); }
FKey FBuilderConfig::PlacementKey() { return KeyOf(FBuilderConfigEntries::PlacementKey()); }
FKey FBuilderConfig::SideKey() { return KeyOf(FBuilderConfigEntries::SideKey()); }
FKey FBuilderConfig::FlipKey() { return KeyOf(FBuilderConfigEntries::FlipKey()); }
bool FBuilderConfig::PairsHalfFoundations() { return ToggleOf(FBuilderConfigEntries::PairHalfFoundations()); }
double FBuilderConfig::MaxSlopeTiltDegrees() { return NumberOf(FBuilderConfigEntries::MaxSlopeTilt()); }
bool FBuilderConfig::ShowsPreviewBehindWalls() { return ToggleOf(FBuilderConfigEntries::ShowBehindWalls()); }
float FBuilderConfig::PreviewBehindWallsOpacity() { return NumberOf(FBuilderConfigEntries::BehindWallsOpacity()); }
bool FBuilderConfig::ShowsKeyPanel() { return ToggleOf(FBuilderConfigEntries::ShowKeyPanel()); }
float FBuilderConfig::KeyPanelSize() { return NumberOf(FBuilderConfigEntries::KeyPanelSize()); }
float FBuilderConfig::KeyPanelTop() { return NumberOf(FBuilderConfigEntries::KeyPanelTop()); }

const UConfigProperty *FBuilderConfig::Find(const FBuilderConfigEntry &Entry)
{
	const UConfigPropertySection *Root = UBuilderConfigRegistrar::CurrentSettings();
	const TObjectPtr<UConfigProperty> *Section = Root ? Root->SectionProperties.Find(Entry.Section) : nullptr;
	const UConfigPropertySection *SectionProperty = Section ? Cast<UConfigPropertySection>(*Section) : nullptr;
	const TObjectPtr<UConfigProperty> *Property = SectionProperty ? SectionProperty->SectionProperties.Find(Entry.Name) : nullptr;
	return Property ? Property->Get() : nullptr;
}

FKey FBuilderConfig::KeyOf(const FBuilderConfigEntry &Entry)
{
	const UConfigPropertyString *Property = Cast<UConfigPropertyString>(Find(Entry));
	const FKey Chosen(Property ? FName(*Property->Value.TrimStartAndEnd()) : NAME_None);
	return Chosen.IsValid() ? Chosen : FKey(FName(*Entry.DefaultKey));
}

bool FBuilderConfig::ToggleOf(const FBuilderConfigEntry &Entry)
{
	const UConfigPropertyBool *Property = Cast<UConfigPropertyBool>(Find(Entry));
	return Property ? Property->Value : Entry.bDefaultToggle;
}

float FBuilderConfig::NumberOf(const FBuilderConfigEntry &Entry)
{
	const UConfigPropertyFloat *Property = Cast<UConfigPropertyFloat>(Find(Entry));
	const float Value = Property ? Property->Value : Entry.DefaultNumber;
	return FMath::IsFinite(Value) ? FMath::Clamp(Value, Entry.LowestNumber, Entry.HighestNumber) : Entry.DefaultNumber;
}
