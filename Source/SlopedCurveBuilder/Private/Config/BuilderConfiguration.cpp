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
	const TCHAR *const Section = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertySection.BP_ConfigPropertySection_C");
	const TCHAR *const Toggle = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyBool.BP_ConfigPropertyBool_C");
	const TCHAR *const Number = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyFloat.BP_ConfigPropertyFloat_C");
	const TCHAR *const Text = TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyString.BP_ConfigPropertyString_C");

	template <typename PropertyType>
	PropertyType *Make(UObject &Outer, const TCHAR *WidgetClassPath, const TCHAR *Name)
	{
		UClass *WidgetClass = LoadClass<PropertyType>(nullptr, WidgetClassPath);
		return NewObject<PropertyType>(&Outer, WidgetClass ? WidgetClass : PropertyType::StaticClass(), Name);
	}

	template <typename PropertyType, typename ValueType>
	PropertyType *MakeWithDefault(UObject &Outer, const TCHAR *WidgetClassPath, const TCHAR *Name, const ValueType &Default)
	{
		PropertyType *Property = Make<PropertyType>(Outer, WidgetClassPath, Name);
		Property->DefaultValue = Default;
		Property->Value = Default;
		return Property;
	}

	UConfigProperty *MakeSlider(UObject &Outer, const FBuilderConfigEntry &Entry)
	{
		UConfigPropertyFloat *Property = MakeWithDefault<UConfigPropertyFloat>(Outer, Number, Entry.Name, Entry.DefaultNumber);
		if (UCP_Float *Slider = Cast<UCP_Float>(Property))
		{
			Slider->WidgetType = ECP_FloatWidgetType::CPF_Slider;
			Slider->MinValue = Entry.LowestNumber;
			Slider->MaxValue = Entry.HighestNumber;
		}
		return Property;
	}

	UConfigProperty *MakeFor(UObject &Outer, const FBuilderConfigEntry &Entry)
	{
		switch (Entry.Type)
		{
		case EBuilderConfigType::Key:
			return MakeWithDefault<UConfigPropertyString>(Outer, Text, Entry.Name, Entry.DefaultKey);
		case EBuilderConfigType::Toggle:
			return MakeWithDefault<UConfigPropertyBool>(Outer, Toggle, Entry.Name, Entry.bDefaultToggle);
		default:
			return MakeSlider(Outer, Entry);
		}
	}
}

UBuilderConfiguration::UBuilderConfiguration()
{
	ConfigId = Id();
	DisplayName = NSLOCTEXT("SlopedCurveBuilder", "Config.Title", "Sloped Curve Builder");
}

FConfigId UBuilderConfiguration::Id()
{
	return FConfigId{TEXT("SlopedCurveBuilder"), TEXT("")};
}

void UBuilderConfiguration::DescribeSettings()
{
	if (RootSection)
	{
		return;
	}
	RootSection = BuilderConfigurationWidgets::Make<UConfigPropertySection>(*this, BuilderConfigurationWidgets::Section, TEXT("Root"));
	ListDownward(*RootSection, FText::GetEmpty());
	for (const FBuilderConfigEntry *Entry : FBuilderConfigEntries::All())
	{
		UConfigPropertySection *Section = SectionFor(Entry->Section);
		Section->SectionProperties.Add(Entry->Name, MakeProperty(*Section, *Entry));
	}
}

UConfigPropertySection *UBuilderConfiguration::SectionFor(const FBuilderConfigSection &Section)
{
	if (TObjectPtr<UConfigProperty> *Existing = RootSection->SectionProperties.Find(Section.Name))
	{
		return CastChecked<UConfigPropertySection>(*Existing);
	}
	UConfigPropertySection *Property = BuilderConfigurationWidgets::Make<UConfigPropertySection>(*RootSection, BuilderConfigurationWidgets::Section, Section.Name);
	Property->DisplayName = Section.DisplayName;
	ListDownward(*Property, Section.DisplayName);
	RootSection->SectionProperties.Add(Section.Name, Property);
	return Property;
}

void UBuilderConfiguration::ListDownward(UConfigPropertySection &Section, const FText &Header)
{
	if (UCP_Section *Listed = Cast<UCP_Section>(&Section))
	{
		Listed->WidgetType = ECP_SectionWidgetType::CPS_Vertical;
		Listed->HasHeader = !Header.IsEmpty();
		Listed->HeaderText = Header;
	}
}

UConfigProperty *UBuilderConfiguration::MakeProperty(UObject &Outer, const FBuilderConfigEntry &Entry)
{
	UConfigProperty *Property = BuilderConfigurationWidgets::MakeFor(Outer, Entry);
	Property->DisplayName = Entry.DisplayName;
	Property->Tooltip = Entry.Tooltip;
	return Property;
}
