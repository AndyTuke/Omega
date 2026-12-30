#pragma once

#include "Audio/VolcaKeysEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcakeys
{
class VolcaKeysProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcakeys;

    VolcaKeysProcessor();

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

    mutable VolcaKeysEngine engine; // its notes are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>*voicing = nullptr, *footage = nullptr, *lfoWave = nullptr, *trigSync = nullptr, *stepTrigger = nullptr, *tempoDelay = nullptr, *metronome = nullptr;
};
} // namespace omega::volcakeys
