#include "Plugin/LmDrumProcessor.h"

#include "Plugin/LmDrumFactoryPresets.h"
#include "UI/LmDrumEditor.h"

namespace omega::lmdrum
{
juce::AudioProcessorValueTreeState::ParameterLayout LmDrumProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addDrumParameters (layout, machineInfo);
    return layout;
}

LmDrumProcessor::LmDrumProcessor() : DrumMachineProcessor (product, "OmegaLmDrum", machineInfo, knobSpecs, numKnobs, createLayout())
{
    captureDefaultState();
}

juce::AudioProcessorEditor* LmDrumProcessor::createEditor() { return new LmDrumEditor (*this); }

const std::vector<omega::FactoryPreset>& LmDrumProcessor::presetTable() const { return factoryPresets(); }

juce::String LmDrumProcessor::beatName (const DrumPattern& p) const
{
    for (const auto& b : beats)
        if (b.pattern == p)
            return b.name;
    return {};
}
} // namespace omega::lmdrum
