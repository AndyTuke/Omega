#pragma once

#include "Audio/VolcaBassEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcabass
{
class VolcaBassProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcabass;

    VolcaBassProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    StepNotes& notes() noexcept { return engine.notes(); }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    mutable VolcaBassEngine engine; // its notes are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numOscillators> mutes {}, waves {};
    std::atomic<float>*group = nullptr, *vco = nullptr, *lfoAmp = nullptr, *lfoPitch = nullptr, *lfoCutoff = nullptr, *lfoWave = nullptr, *sustain = nullptr, *ampEg = nullptr;
};
} // namespace omega::volcabass
