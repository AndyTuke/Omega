#pragma once

#include "Audio/VolcaBeatsEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcabeats
{
juce::String partId (int part, const char* what);         // "p1Level"
juce::String stutterId (int whose, const char* what);     // "p1Time", or "allTime"

class VolcaBeatsProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcabeats;

    VolcaBeatsProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    std::uint32_t takeStruck() noexcept { return struckView.exchange (0, std::memory_order_relaxed); } // for the window's flashing knobs

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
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

    VolcaBeatsEngine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numStutters> times {}, depths {};
    std::array<std::atomic<float>*, numRecorded> speeds {};
    std::array<std::atomic<float>*, numParts> mutes {};
    std::atomic<float>*globalStutter = nullptr, *recordsStutter = nullptr, *recordsSpeed = nullptr;
    std::atomic<std::uint32_t> struckView { 0 };
};
} // namespace omega::volcabeats
