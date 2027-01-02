#include "Plugin/ProcessorBase.h"

#include <cmath>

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
        // A knob's value changes in its last digit each time it goes through its 0 to 1 range, so one not
        // moved since the load is saved as it was loaded: a project saved many times never drifts.
        for (auto child : state)
            if (const auto loaded = loadedValues.find (child.getProperty ("id").toString()); loaded != loadedValues.end())
            {
                const double was = loaded->second, now = child.getProperty ("value");
                if (std::abs (now - was) <= 1.0e-6 * std::abs (was))
                    child.setProperty ("value", loaded->second, nullptr);
            }
    }
    if (numSeparateOutputs() > 0)
        state.setProperty (separateOutputsProperty, usesSeparateOutputs() ? 1 : 0, nullptr);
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
    for (auto child : tree) // a damaged number: that knob starts from its default, and nothing downstream meets a value that is none
        if (child.hasProperty ("value") && ! std::isfinite ((double) child.getProperty ("value")))
            child.removeProperty ("value", nullptr);
    const ScopedLoad load (*this);
    {
        const juce::ScopedLock lock (treeLock);
        loadedValues.clear(); // read before replaceState, which writes the changed last digits into the tree
        for (const auto child : tree)
            if (child.hasProperty ("id") && child.hasProperty ("value"))
                loadedValues[child.getProperty ("id").toString()] = child.getProperty ("value");
        apvts.replaceState (tree);
    }
    separateOutputs = (int) tree.getProperty (separateOutputsProperty, 0) != 0;
    readExtraState (tree);
    // Every parameter may have changed: a CLAP host is told to read them all again (the wrapper asks
    // for a rescan only on a program change), a VST3 host to refresh its values.
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true));
    return true;
}

void ProcessorBase::setSeparateOutputs (bool on)
{
    separateOutputs = on;
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void ProcessorBase::captureDefaultState()
{
    defaultState = stateAsXml();
}

void ProcessorBase::restoreDefaultState()
{
    if (defaultState != nullptr)
        restorePreset (*defaultState);
}

void ProcessorBase::restoreDefaultSound()
{
    if (defaultState == nullptr)
        return;
    juce::XmlElement sound (*defaultState);
    for (const auto& name : playersOwn()) // a state that does not mention them leaves them as they are
    {
        sound.removeAttribute (name);
        sound.deleteAllChildElementsWithTagName (name);
    }
    restorePreset (sound);
}

bool ProcessorBase::restorePreset (const juce::XmlElement& preset)
{
    if (! preset.hasTagName (savedStateType.toString()))
        return false;
    juce::XmlElement xml (preset);
    xml.setAttribute (separateOutputsProperty, usesSeparateOutputs() ? 1 : 0);
    if (const auto now = stateAsXml(); now != nullptr && now->hasAttribute (runningProperty))
        xml.setAttribute (runningProperty, now->getStringAttribute (runningProperty));
    if (const auto* run = apvts.getRawParameterValue (runParameterId))
    {
        auto* saved = xml.getChildByAttribute ("id", runParameterId);
        if (saved == nullptr)
        {
            saved = xml.createNewChildElement ("PARAM");
            saved->setAttribute ("id", runParameterId);
        }
        saved->setAttribute ("value", (double) run->load());
    }
    return restoreStateFromXml (xml);
}

void ProcessorBase::prepareBypass (double sampleRate) noexcept
{
    bypassStep = (float) (1.0 / (0.010 * sampleRate));
    bypassGain = 1.0f;
    playedSincePrepare = false;
}

void ProcessorBase::fade (juce::AudioBuffer<float>& buffer, float direction) noexcept
{
    const float from = bypassGain;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* samples = buffer.getWritePointer (channel);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            samples[i] *= juce::jlimit (0.0f, 1.0f, from + direction * bypassStep * (float) (i + 1));
    }
    bypassGain = juce::jlimit (0.0f, 1.0f, from + direction * bypassStep * (float) buffer.getNumSamples());
}

void ProcessorBase::fadeAfterBypass (juce::AudioBuffer<float>& buffer) noexcept
{
    playedSincePrepare = true;
    if (! inBypassedBlock && bypassGain < 1.0f)
        fade (buffer, 1.0f);
}

void ProcessorBase::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (! playedSincePrepare || bypassGain <= 0.0f)
    {
        bypassGain = 0.0f;
        buffer.clear();
        midi.clear();
        return;
    }
    inBypassedBlock = true;
    processBlock (buffer, midi);
    inBypassedBlock = false;
    fade (buffer, -1.0f);
    if (bypassGain <= 0.0f)
    {
        releaseHeldNotes();
        endSentNotes (midi);
    }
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
