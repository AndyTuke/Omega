#include "Plugin/ProcessorBase.h"

namespace omega
{
ProcessorBase::ProcessorBase (const BusesProperties& buses,
                              const juce::Identifier& stateType,
                              juce::AudioProcessorValueTreeState::ParameterLayout layout)
    : AudioProcessor (buses),
      apvts (*this, nullptr, stateType, std::move (layout))
{
}

std::atomic<float>* ProcessorBase::parameterPointer (const juce::String& id) const
{
    auto* p = apvts.getRawParameterValue (id);
    jassert (p != nullptr);   // the id must be in the product's parameter layout
    return p;
}

void ProcessorBase::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeExtraState (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ProcessorBase::setStateInformation (const void* data, int sizeInBytes)
{
    // A broken or foreign state is ignored rather than partly applied.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            readExtraState (apvts.state);
        }
}
} // namespace omega
