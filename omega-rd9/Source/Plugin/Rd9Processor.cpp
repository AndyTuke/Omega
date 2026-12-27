#include "Plugin/Rd9Processor.h"

#include "Plugin/Rd9FactoryPresets.h"
#include "UI/Rd9Editor.h"

namespace omega::rd9
{
juce::AudioProcessorValueTreeState::ParameterLayout Rd9Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addDrumParameters (layout, machineInfo);
    addChoice (layout, "fill", "Auto Fill Plays", { "1", "2", "3", "4" }, 0);
    return layout;
}

Rd9Processor::Rd9Processor() : DrumMachineProcessor (product, "OmegaRd9", machineInfo, knobSpecs, numKnobs, createLayout())
{
    fillChoice = parameterPointer ("fill");
    captureDefaultState();
}

void Rd9Processor::readPanel()
{
    Settings s;
    s.fill = juce::jlimit (0, 3, juce::roundToInt (fillChoice->load()));
    readPanelInto (engine, s);
}

juce::AudioProcessorEditor* Rd9Processor::createEditor() { return new Rd9Editor (*this); }

const std::vector<omega::FactoryPreset>& Rd9Processor::presetTable() const { return factoryPresets(); }

juce::String Rd9Processor::beatName (const DrumPattern& p) const
{
    for (const auto& b : beats)
        if (b.pattern == p)
            return b.name;
    return {};
}
} // namespace omega::rd9
