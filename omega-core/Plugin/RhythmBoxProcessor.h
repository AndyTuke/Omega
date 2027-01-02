#pragma once

#include <Plugin/SynthProcessor.h>
#include <Sequencer/DrumSequencer.h>
#include <Sequencer/DrumSongs.h>
#include <Sequencer/SyncSource.h>

namespace omega
{
// The plugin shell of a preset rhythm box made programmable: 32 patterns kept in the project, edited one instrument at a time
// with sixteen step keys (StepKeyPanel), and the four ways its steps can be timed. A product adds its engine, its knobs
// and what its instruments are. Its songs are the panel's tracks: as many as its INSTRUMENT
// knob has places, which chooses between them. The window reads and edits patterns and songs at any time: neither has locks.
class RhythmBoxProcessor : public SynthProcessor
{
public:
    using SynthProcessor::SynthProcessor;

    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "patterns", "songs" }; }

    // ---- The product's own
    virtual DrumSequencer& sequencer() noexcept = 0;
    virtual const DrumSequencer& sequencer() const noexcept = 0;
    virtual juce::String chosenName() const = 0;                               // the instrument the step keys work on
    virtual std::uint64_t chosenSteps (const DrumPattern&) const noexcept = 0; // and its steps
    virtual void setChosenStep (int pattern, int step, bool on) noexcept = 0;
    virtual DrumPattern madeUpPattern (std::uint32_t seed, int length, int stepsPerQuarter) const = 0;
    virtual juce::String rhythmName (const DrumPattern&) const { return {}; }  // when it still is one of the machine's own

    enum class SongMode { none, play, write }; // where MODE is
    virtual SongMode songMode() const noexcept = 0;
    virtual int chosenPlace() const noexcept = 0; // of the INSTRUMENT knob

    // ---- Songs. In write mode the pattern parameter is what the bar gets, so it is what plays and what the panel shows.
    DrumSongs& songs() noexcept { return allSongs; }
    const DrumSongs& songs() const noexcept { return allSongs; }
    int songNow() const noexcept { return chosenPlace(); }
    int playingBar() const noexcept { return barView.load (std::memory_order_relaxed); } // -1: no song plays
    void setFirstBar (int bar) noexcept { firstBar.store (std::max (0, bar), std::memory_order_relaxed); } // where START begins, but not a DAW
    int getFirstBar() const noexcept { return firstBar.load (std::memory_order_relaxed); }
    void leapToSign() noexcept; // when the bar now playing ends; any thread
    void tellHostOfEdit() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }

    // ---- Patterns (message thread)
    int selectedPattern() const noexcept;
    DrumPattern pattern (int index) const noexcept { return sequencer().pattern (index); }
    void setPattern (int index, const DrumPattern&);
    void toggleStep (int index, int step);
    // "I-1" to "II-16", and the rhythm's name when it still is one of the machine's own.
    static juce::String patternName (int index);
    juce::String patternTitle (int index) const;

    // What the panel shows, published by the audio thread each block.
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    int playingPattern() const noexcept { return patternView.load (std::memory_order_relaxed); }
    int playingStepsPerQuarter() const noexcept { return pattern (playingPattern()).stepsPerQuarter; }

protected:
    virtual int numVoices() const noexcept = 0; // rows of a pattern to save

    bool wantsHostTempo() const noexcept override { const int source = choiceIn (sync, numSyncSources); return source == syncMidi || source == syncUsb; }
    static void addStepParameters (juce::AudioProcessorValueTreeState::ParameterLayout&);
    void cacheStepParameters(); // in the product's constructor. TAP is the first of its buttons

    // Audio thread.
    template <typename Settings>
    void readSteps (Settings& s, bool midiClock) noexcept
    {
        const int source = choiceIn (sync, numSyncSources);
        s.hostSync = (source == syncMidi || source == syncUsb) && canSyncToHost();
        s.waitForSync = source == syncTrigger;
        s.syncRate = choiceIn (syncRate, (int) syncRates.size());
        s.run = mayRun (isOn (run), midiClock);
        allSongs.play (sequencer(), songMode() == SongMode::play ? songNow() : -1, getFirstBar());
    }
    template <typename Engine>
    static void sendClockTo (Engine& engine, const juce::MidiMessage& m)
    {
        if (m.isMidiClock())         engine.transport().midiClockPulse();
        else if (m.isMidiStart())    engine.midiStart();
        else if (m.isMidiContinue()) engine.transport().midiContinue();
        else if (m.isMidiStop())     engine.transport().midiStop();
    }
    template <typename Engine>
    void publish (const Engine& engine) noexcept
    {
        stepView.store (engine.playingStep(), std::memory_order_relaxed);
        patternView.store (engine.sequencer().playingPattern(), std::memory_order_relaxed);
        barView.store (engine.playingStep() < 0 ? -1 : engine.sequencer().playingSongPart(), std::memory_order_relaxed);
    }
    static bool isOn (const std::atomic<float>* p) noexcept { return p->load() > 0.5f; }
    static int choiceIn (const std::atomic<float>* p, int count) noexcept { return juce::jlimit (0, count - 1, juce::roundToInt (p->load())); }

private:
    std::atomic<float>*patternChoice = nullptr, *run = nullptr, *sync = nullptr, *syncRate = nullptr;
    std::atomic<int> stepView { -1 }, patternView { 0 }, barView { -1 }, firstBar { 0 };
    DrumSongs allSongs;
};
} // namespace omega
