#include "Config/BuilderConfiguration.h"

#include "Config/BuilderConfigEntries.h"
#include "Configuration/Properties/ConfigPropertyBool.h"
#include "Configuration/Properties/ConfigPropertyFloat.h"
#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/ConfigPropertyString.h"
#include "Configuration/Properties/WidgetExtension/CP_Float.h"
#include "Configuration/Properties/WidgetExtension/CP_Section.h"

namespace BuilderConfigurationWidgets
{
	const TCHAR* const Section = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertySection.BP_ConfigPropertySection_C");
	const TCHAR* const Toggle = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyBool.BP_ConfigPropertyBool_C");
	const TCHAR* const Number = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyFloat.BP_ConfigPropertyFloat_C");
	const TCHAR* const Text = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyString.BP_ConfigPropertyString_C");

	template <typename PropertyType>
	PropertyType* Make(UObject& Outer, const TCHAR* WidgetClassPath, const TCHAR* Name)
	{
		UClass* WidgetClass = LoadClass<PropertyType>(nullptr, WidgetClassPath);
		return NewObject<PropertyType>(&Outer, WidgetClass ? WidgetClass : PropertyType::StaticClass(), Name);
	}
}

UBuilderConfiguration::UBuilderConfiguration()
{
	ConfigId = Id();
	DisplayName = NSLOCTEXT("SmoothSlopeBuilder", "Config.Title", "Smooth Slope Builder");
}

FConfigId UBuilderConfiguration::Id()
{
	return FConfigId{TEXT("SmoothSlopeBuilder"), TEXT("")};
}

void UBuilderConfiguration::DescribeSettings()
{
	if (RootSection)
	{
		return;
	}
	RootSection = BuilderConfigurationWidgets::Make<UConfigPropertySection>(*this, BuilderConfigurationWidgets::Section, TEXT("Root"));
	ListDownward(*RootSection, FText::GetEmpty());
	for (const FBuilderConfigEntry* Entry : FBuilderConfigEntries::All())
	{
		UConfigPropertySection* Section = SectionFor(Entry->Section);
		Section->SectionProperties.Add(Entry->Name, MakeProperty(*Section, *Entry));
	}
}

UConfigPropertySection* UBuilderConfiguration::SectionFor(const TCHAR* Section)
{
	if (TObjectPtr<UConfigProperty>* Existing = RootSection->SectionProperties.Find(Section))
	{
		return CastChecked<UConfigPropertySection>(*Existing);
	}
	UConfigPropertySection* Made = BuilderConfigurationWidgets::Make<UConfigPropertySection>(*RootSection, BuilderConfigurationWidgets::Section, Section);
	Made->DisplayName = FBuilderConfigEntries::SectionName(Section);
	ListDownward(*Made, Made->DisplayName);
	RootSection->SectionProperties.Add(Section, Made);
	return Made;
}

void UBuilderConfiguration::ListDownward(UConfigPropertySection& Section, const FText& Header)
{
	if (UCP_Section* Listed = Cast<UCP_Section>(&Section))
	{
		Listed->WidgetType = ECP_SectionWidgetType::CPS_Vertical;
		Listed->HasHeader = !Header.IsEmpty();
		Listed->HeaderText = Header;
	}
}

UConfigProperty* UBuilderConfiguration::MakeProperty(UObject& Outer, const FBuilderConfigEntry& Entry) const
{
	UConfigProperty* Made = nullptr;
	switch (Entry.Type)
	{
	case EBuilderConfigType::Key:
	{
		UConfigPropertyString* Key = BuilderConfigurationWidgets::Make<UConfigPropertyString>(Outer, BuilderConfigurationWidgets::Text, Entry.Name);
		Key->DefaultValue = Entry.DefaultKey;
		Key->Value = Entry.DefaultKey;
		Made = Key;
		break;
	}
	case EBuilderConfigType::Toggle:
	{
		UConfigPropertyBool* Toggle = BuilderConfigurationWidgets::Make<UConfigPropertyBool>(Outer, BuilderConfigurationWidgets::Toggle, Entry.Name);
		Toggle->DefaultValue = Entry.bDefaultToggle;
		Toggle->Value = Entry.bDefaultToggle;
		Made = Toggle;
		break;
	}
	default:
	{
		UConfigPropertyFloat* Number = BuilderConfigurationWidgets::Make<UConfigPropertyFloat>(Outer, BuilderConfigurationWidgets::Number, Entry.Name);
		Number->DefaultValue = Entry.DefaultNumber;
		Number->Value = Entry.DefaultNumber;
		if (UCP_Float* Slider = Cast<UCP_Float>(Number))
		{
			Slider->WidgetType = ECP_FloatWidgetType::CPF_Slider;
			Slider->MinValue = Entry.LowestNumber;
			Slider->MaxValue = Entry.HighestNumber;
		}
		Made = Number;
		break;
	}
	}
	Made->DisplayName = Entry.DisplayName;
	Made->Tooltip = Entry.Tooltip;
	return Made;
}
