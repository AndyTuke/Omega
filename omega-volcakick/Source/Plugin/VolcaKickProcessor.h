#pragma once

#include "Audio/VolcaKickEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcakick
{
class VolcaKickProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcakick;

    VolcaKickProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    StepNotes& notes() noexcept { return engine.notes(); }
    // What TOUCH FX does to the sound just now, a bit for each key held down. It is played, so it is not saved.
    void setEffects (std::uint32_t keys) noexcept { effects.store (keys, std::memory_order_relaxed); }
    std::uint32_t effectsNow() const noexcept { return effects.load (std::memory_order_relaxed); }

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

    mutable VolcaKickEngine engine; // its notes are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>*roll = nullptr, *octaveUp = nullptr, *twoOctavesUp = nullptr, *sustain = nullptr;
    std::atomic<std::uint32_t> effects { 0 };
};
} // namespace omega::volcakick
