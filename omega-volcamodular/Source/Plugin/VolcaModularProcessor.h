#pragma once

#include "Audio/VolcaModularEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcamodular
{
class VolcaModularProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcamodular;

    VolcaModularProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    StepNotes& notes() noexcept { return engine.notes(); }
    // What the two lamps beside WOGGLE follow.
    bool isSteppedUp() const noexcept { return steppedUp.load (std::memory_order_relaxed); }
    bool isSmoothUp() const noexcept { return smoothUp.load (std::memory_order_relaxed); }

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

    mutable VolcaModularEngine engine; // its notes are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, 12> cents {}; // of each note, from C
    std::atomic<float>*octave = nullptr, *longGates = nullptr, *order = nullptr;
    std::atomic<bool> steppedUp { false }, smoothUp { false };
};
} // namespace omega::volcamodular
