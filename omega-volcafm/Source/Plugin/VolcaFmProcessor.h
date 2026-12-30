#pragma once

#include "Audio/VolcaFmEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcafm
{
class VolcaFmProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcafm;

    VolcaFmProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    StepNotes& notes() noexcept { return engine.notes(); }
    ProgramBank& programs() noexcept { return engine.programs(); }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void handleLongMidi (const juce::uint8*, int) override;
    bool isStereo() const noexcept override { return true; }
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    mutable VolcaFmEngine engine; // its notes and programs are read to be saved
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>*program = nullptr, *voiceMode = nullptr, *chorusOn = nullptr, *reverbOn = nullptr, *arpOn = nullptr, *byNotes = nullptr;
};
} // namespace omega::volcafm
