#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace omega
{
// Shared base for every Omega plugin: owns the APVTS and saves and restores it.
// A product supplies its parameter layout, its audio processing and its editor.
class ProcessorBase : public juce::AudioProcessor
{
public:
    ProcessorBase (const BusesProperties& buses,
                   const juce::Identifier& stateType,
                   juce::AudioProcessorValueTreeState::ParameterLayout layout);
    ~ProcessorBase() override = default;

    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return JucePlugin_WantsMidiInput; }
    bool producesMidi() const override { return JucePlugin_ProducesMidiOutput; }
    bool isMidiEffect() const override { return JucePlugin_IsMidiEffect; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }

protected:
    // Hooks for a product's state that is not a parameter (a sequencer's pattern). Both run on the
    // message thread: write into the tree being saved, read back from the tree being loaded.
    virtual void writeExtraState (juce::ValueTree&) const {}
    virtual void readExtraState (const juce::ValueTree&) {}

    // Cached once for the audio thread; never look a parameter up per block.
    std::atomic<float>* parameterPointer (const juce::String& id) const;

    juce::AudioProcessorValueTreeState apvts;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProcessorBase)
};
} // namespace omega
