#pragma once

#include "Audio/LabyrinthEngine.h"

#include <Plugin/ProcessorBase.h>
#include <juce_dsp/juce_dsp.h>

#include <memory>
#include <vector>

namespace omega::labyrinth
{
// The plugin shell: host parameters in, the engine's sound out. The engine runs at twice the
// host rate (folding, saturation and audio-rate patching all make aliasing), then is decimated.
class LabyrinthProcessor : public omega::ProcessorBase
{
public:
    LabyrinthProcessor();

    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    LabyrinthEngine engine;

    // Parameter pointers, cached once at construction (never looked up per block).
    std::vector<std::atomic<float>*> knobParameters, cableParameters;
    std::atomic<float>* orderParameter = nullptr;
    std::atomic<float>* autoTriggerParameter = nullptr;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> silence, mono;
};
} // namespace omega::labyrinth
