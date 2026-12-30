#pragma once

#include "Audio/Sq64Engine.h"
#include "Audio/Sq64Params.h"

#include <Plugin/SequencerProcessor.h>

namespace omega::sq64
{
// The plugin shell of the 64-pad sequencer: no sound, only the notes it sends and what the sockets carry. The project being
// played is edited by the window while the audio thread plays it; the saved ones wait here as they are written to the state.
class Sq64Processor : public omega::SequencerProcessor, private Sq64Engine::Listener, private juce::Timer
{
public:
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::sq64);

    Sq64Processor();
    ~Sq64Processor() override;

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree& state) const override;
    void readExtraState (const juce::ValueTree& state) override;
    juce::StringArray playersOwn() const override { return { "PROJECTS" }; }

    Project& project() noexcept { return data; }

    // ---- The 64 projects (message thread)
    bool hasProject (int slot) const;
    juce::String projectName (int slot) const;
    int currentProject() const noexcept { return current.load(); }
    void loadProject (int slot); // while it plays, at the next bar
    void saveProject (int slot);
    void clearProject (int slot); // a saved one; -1: the one being played

    // ---- For the panel and the tests
    std::uint32_t stepsInAll() const noexcept;
    bool isRunning() const noexcept { return runs.load (std::memory_order_relaxed); }
    int projectsLoaded() const noexcept { return loads.load(); }
    double shownTempo() const noexcept { return bpm.load (std::memory_order_relaxed); } // the one it plays at
    static constexpr int numLights = outSync;                                              // one at each voltage and trigger socket
    float takeLight (int socket) noexcept { return lights[(size_t) socket].exchange (0.0f, std::memory_order_relaxed); } // the most since it was last asked, 0 to 1
    void projectEdited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); } // there is something to save

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double tempo, bool playing) noexcept override { engine.setHostTransport (ppq, tempo, playing); hostTempo = tempo; }
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void noteChanged (int channel, int note, bool on, int velocity) override { sendNote (channel, note, on, velocity); }
    void controllerChanged (int channel, int number, int value) override { sendControl (juce::MidiMessage::controllerEvent (channel, number, value)); }
    void timerCallback() override;
    void play (std::unique_ptr<Content>, bool atOnce);

    Project data;
    std::array<juce::ValueTree, numProjects> saved; // under the project's lock
    Sq64Engine engine { data, *this };
    using Value = std::atomic<float>*;
    Value tempoValue = nullptr, swingValue = nullptr, run = nullptr, source = nullptr;
    std::array<Value, numLines> muteValues {};
    std::array<std::atomic<float>, numLights> lights {};
    std::array<float, numLights> brightest {}; // of this block
    std::atomic<bool> runs { false };
    std::atomic<double> bpm { 120.0 };
    double hostTempo = 120.0; // the audio thread's
    std::atomic<int> loads { 0 }, current { 0 };
    std::atomic<int> askedFor { -1 }, programToSend { -1 }; // a project by program change, in and out
};
} // namespace omega::sq64
