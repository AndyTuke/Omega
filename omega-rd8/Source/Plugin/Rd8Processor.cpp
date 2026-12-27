#include "Plugin/Rd8Processor.h"

#include "Plugin/Rd8FactoryPresets.h"
#include "UI/Rd8Editor.h"

namespace omega::rd8
{
juce::AudioProcessorValueTreeState::ParameterLayout Rd8Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addDrumParameters (layout, machineInfo);
    for (const auto& s : switchSpecs)
        addChoice (layout, s.id, s.name, { s.off, s.on }, 0);
    addChoice (layout, "fill", "Auto Fill Plays", { "1", "2", "3", "4" }, 0);
    return layout;
}

Rd8Processor::Rd8Processor() : DrumMachineProcessor (product, "OmegaRd8", machineInfo, knobSpecs, numKnobs, createLayout())
{
    for (size_t i = 0; i < switches.size(); ++i)
        switches[i] = parameterPointer (switchSpecs[i].id);
    fillChoice = parameterPointer ("fill");
    captureDefaultState();
}

void Rd8Processor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < switches.size(); ++i)
        s.switches[i] = switches[i]->load() > 0.5f;
    s.fill = juce::jlimit (0, 3, juce::roundToInt (fillChoice->load()));
    readPanelInto (engine, s);
}

juce::AudioProcessorEditor* Rd8Processor::createEditor() { return new Rd8Editor (*this); }

const std::vector<omega::FactoryPreset>& Rd8Processor::presetTable() const { return factoryPresets(); }

juce::String Rd8Processor::beatName (const DrumPattern& p) const
{
    for (const auto& b : beats)
        if (b.pattern == p)
            return b.name;
    return {};
}
} // namespace omega::rd8
