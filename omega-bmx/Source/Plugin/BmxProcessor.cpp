#include "Plugin/BmxProcessor.h"

#include "Plugin/BmxFactoryPresets.h"
#include "UI/BmxEditor.h"

namespace omega::bmx
{
juce::AudioProcessorValueTreeState::ParameterLayout BmxProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addDrumParameters (layout, machineInfo);
    for (const auto& card : cardNames)
        addChoice (layout, (juce::String (card.id) + "Assign").toRawUTF8(), (juce::String (card.name) + " Control Turns").toRawUTF8(),
                   juce::StringArray (assignable, (int) std::size (assignable)), 0);
    return layout;
}

BmxProcessor::BmxProcessor() : DrumMachineProcessor (product, "OmegaBmx", machineInfo, knobSpecs, numKnobs, createLayout())
{
    captureDefaultState();
}

juce::AudioProcessorEditor* BmxProcessor::createEditor() { return new BmxEditor (*this); }

const std::vector<omega::FactoryPreset>& BmxProcessor::presetTable() const { return factoryPresets(); }

juce::String BmxProcessor::beatName (const DrumPattern& p) const
{
    for (const auto& b : beats)
        if (b.pattern == p)
            return b.name;
    return {};
}
} // namespace omega::bmx
