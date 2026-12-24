#include "Plugin/ProcessorBase.h"

namespace omega
{
ProcessorBase::ProcessorBase (const ProductInfo& product,
                              const BusesProperties& buses,
                              const juce::Identifier& stateType,
                              juce::AudioProcessorValueTreeState::ParameterLayout layout)
    : AudioProcessor (buses),
      apvts (*this, nullptr, stateType, std::move (layout)),
      productInfo (product),
      savedStateType (stateType)
{
    // wrapperType is already set here: JUCE assigns it in the AudioProcessor constructor.
    setCanSyncToHost (wrapperType != wrapperType_Standalone);
}

std::atomic<float>* ProcessorBase::parameterPointer (const juce::String& id) const
{
    auto* p = apvts.getRawParameterValue (id);
    jassert (p != nullptr);   // the id must be in the product's parameter layout
    return p;
}

std::unique_ptr<juce::XmlElement> ProcessorBase::stateAsXml()
{
    juce::ValueTree state;
    {
        const juce::ScopedLock lock (treeLock);
        state = apvts.copyState();
    }
    writeExtraState (state);
    return state.createXml();
}

bool ProcessorBase::restoreStateFromXml (const juce::XmlElement& xml)
{
    // A broken or foreign state is ignored rather than partly applied.
    if (! xml.hasTagName (savedStateType.toString()))
        return false;
    // The extra state is read from the loaded tree itself, not apvts.state, which another thread's
    // load could reassign meanwhile.
    const auto tree = juce::ValueTree::fromXml (xml);
    const ScopedLoad load (*this);
    {
        const juce::ScopedLock lock (treeLock);
        apvts.replaceState (tree);
    }
    readExtraState (tree);
    // Every parameter may have changed: a CLAP host is told to read them all again (the wrapper asks
    // for a rescan only on a program change), a VST3 host to refresh its values.
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    return true;
}

void ProcessorBase::captureDefaultState()
{
    defaultState = stateAsXml();
}

void ProcessorBase::restoreDefaultState()
{
    if (defaultState != nullptr)
        restoreStateFromXml (*defaultState);
}

void ProcessorBase::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = stateAsXml())
        copyXmlToBinary (*xml, destData);
}

void ProcessorBase::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        restoreStateFromXml (*xml);
}
} // namespace omega
