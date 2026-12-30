#pragma once

#include "Audio/VolcaNubassEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcanubass
{
class VolcaNubassProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcanubass;

    VolcaNubassProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    StepNotes& notes() noexcept { return engine.notes(); }
    float glow() const noexcept { return glowView.load (std::memory_order_relaxed); } // of the valve, 0 to 1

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

    mutable VolcaNubassEngine engine; // its notes are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>*wave = nullptr, *lfoWave = nullptr, *lfoAmp = nullptr, *lfoPitch = nullptr, *lfoCutoff = nullptr, *lfoSync = nullptr, *sustain = nullptr, *motionOn = nullptr;
    std::atomic<float> glowView { 0.0f };
};
} // namespace omega::volcanubass
