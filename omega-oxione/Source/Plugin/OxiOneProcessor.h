#pragma once

#include "Audio/OxiOneEngine.h"
#include "Audio/OxiOneParams.h"
#include "Persistence/OxiOneState.h"

#include <Plugin/SequencerProcessor.h>

namespace omega::oxione
{
namespace ids
{
inline constexpr const char* syncSource = "syncSource";
inline constexpr const char* mutes[numSequencers] = { "mute1", "mute2", "mute3", "mute4", "mute5", "mute6", "mute7", "mute8" };
inline constexpr const char* transposes[numSequencers] = { "transpose1", "transpose2", "transpose3", "transpose4", "transpose5", "transpose6", "transpose7", "transpose8" };
}

// The plugin shell of the eight sequencers: no sound, only the notes they send and what the sockets carry. The patterns are
// in the project, which the window edits while the audio thread plays it.
class OxiOneProcessor : public omega::SequencerProcessor, private OxiOneEngine::Listener
{
public:
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::oxione);

    OxiOneProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    juce::StringArray playersOwn() const override { return { shelfName }; }
    void writeExtraState (juce::ValueTree& state) const override;
    void readExtraState (const juce::ValueTree& state) override;

    Project& project() noexcept { return data; }
    // For the panel and the tests: the step each line is on (-1: none), whether it plays, and how often a project was loaded.
    int playingStep (int sequencer, int row) const noexcept { return stepsView[(size_t) (sequencer * numRows + row)].load (std::memory_order_relaxed); }
    std::uint32_t stepsInAll() const noexcept;
    bool isRunning() const noexcept { return runs.load (std::memory_order_relaxed); }
    int projectsLoaded() const noexcept { return loads.load(); }
    double shownTempo() const noexcept { return bpm.load (std::memory_order_relaxed); } // the one it plays at
    void projectEdited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); } // there is something to save

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double tempo, bool playing) noexcept override { engine.setHostTransport (ppq, tempo, playing); hostTempo = tempo; }
    omega::StereoSample tickEngine() noexcept override { engine.tick(); return {}; }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void noteChanged (int channel, int note, bool on, int velocity) override { sendNote (channel, note, on, velocity); }
    void controllerChanged (int channel, int what, int value) override;
    void programChanged (int channel, int bank, int program) override;

    Project data;
    OxiOneEngine engine { data, *this };
    using Value = std::atomic<float>*;
    Value tempoValue = nullptr, run = nullptr, source = nullptr;
    std::array<Value, numSequencers> muteValues {}, transposeValues {};
    std::array<std::atomic<std::int8_t>, numSequencers * numRows> stepsView;
    std::atomic<bool> runs { false };
    std::atomic<double> bpm { 120.0 };
    double hostTempo = 120.0; // the audio thread's
    std::atomic<int> loads { 0 };
};
} // namespace omega::oxione
