#pragma once

#include "Audio/GrindEngine.h"

#include <Persistence/StateHandOff.h>
#include <Plugin/SynthProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::grind
{
// The ids of the host parameters that are not in the tables of knobs and choices. A press is a button's parameter going on;
// HOLD, SHIFT and the thirteen keys last as long as theirs is on.
const char* buttonId (PanelButton) noexcept;
juce::String keyId (int key);
namespace ids
{
inline constexpr const char *shift = "shift", *pattern = "pattern";
}

// The plugin shell for the digital-oscillator synth: host parameters in, the engine's sound out, and the sequencer's patterns
// kept in the project.
class GrindProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::grind;

    GrindProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "patterns" }; }

    // What the panel shows, published by the audio thread each block.
    struct View
    {
        std::uint8_t stepsOn;             // a bit for each of the page's eight steps
        std::int8_t playStep, editStep;   // -1 for none
        std::uint8_t page, model, length;
        bool running, recording, setEnd, lfoHigh, accentArmed;
        NoteStep step;                    // the one being edited
    };
    View view() const noexcept;

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    GrindEngine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numChoices> choiceParameters {};
    std::array<std::atomic<float>*, numKeys> keyParameters {};
    std::atomic<float>*shift = nullptr, *holdKey = nullptr, *pattern = nullptr;

    std::atomic<std::uint32_t> view0 { 0 }, view1 { 0 };
    StateHandOff<NotePatternMemory> patterns;
};
} // namespace omega::grind
