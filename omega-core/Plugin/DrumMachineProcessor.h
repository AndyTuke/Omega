#pragma once

#include <Plugin/DrumMachineInfo.h>
#include <Plugin/SynthProcessor.h>
#include <Sequencer/DrumSongs.h>
#include <Sequencer/DrumSteps.h>

namespace omega
{
// The plugin shell most drum machines share: 32 patterns kept in the project, pads clicked on the panel, a mixer with
// MUTE, SOLO and SEND for each channel, and the parameters of all that. A product adds its engine and its knobs.
// The window reads patterns through sequencer() at any time: it has no locks.
class DrumMachineProcessor : public SynthProcessor
{
public:
    bool isStereo() const noexcept override { return true; }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "patterns", "songs" }; }

    const DrumMachineInfo& machine() const noexcept { return info; }
    juce::String voiceName (int voice) const { return info.voiceNames[voice]; }

    // ---- The product's own patterns
    virtual DrumSequencer& sequencer() noexcept = 0;
    virtual const DrumSequencer& sequencer() const noexcept = 0;
    virtual void setStep (int pattern, int voice, int step, Loudness) noexcept = 0;
    virtual void randomise (int pattern, int voice, std::uint32_t& dice) noexcept = 0;
    virtual int channelOf (int voice) const noexcept = 0;
    virtual juce::String beatName (const DrumPattern&) const = 0; // when it still is one of ours; else empty

    // ---- Patterns and pads (message thread)
    int selectedPattern() const noexcept;
    void setPattern (int index, const DrumPattern&);
    void patternChanged(); // after an edit through sequencer(): the project has something new to save
    enum Strength { faint, soft, loud, numStrengths }; // faint: the third level of the LmDrum's snare
    void hitPad (int which, Strength s) noexcept { pads[(size_t) s].fetch_or (1u << which, std::memory_order_relaxed); }
    // "A-1" to "B-16", and the beat's name when it still is one of ours.
    static juce::String patternName (int index);
    juce::String patternTitle (int index) const;

    // ---- Songs. They play in place of the chosen pattern while "playSong" is on; an empty one leaves it playing.
    DrumSongs& songs() noexcept { return allSongs; }
    const DrumSongs& songs() const noexcept { return allSongs; }
    int playingBar() const noexcept { return barView.load (std::memory_order_relaxed); } // -1: no song plays
    void setFirstBar (int bar) noexcept { firstBar.store (std::max (0, bar), std::memory_order_relaxed); } // where PLAY begins, but not a DAW

    // What the panel shows, published by the audio thread each block.
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    int playingPattern() const noexcept { return patternView.load (std::memory_order_relaxed); }
    bool isOnMidiClock() const noexcept { return midiClockView.load (std::memory_order_relaxed); }
    bool isSending() const noexcept { return sendView.load (std::memory_order_relaxed); }
    virtual bool isOnTrigger() const noexcept { return false; } // its steps come from a socket
    bool isFilling() const noexcept { return fillView.load (std::memory_order_relaxed); }

protected:
    DrumMachineProcessor (const ProductInfo&, const juce::Identifier& stateType, const DrumMachineInfo&, const KnobSpec* knobSpecs, int numKnobs,
                          juce::AudioProcessorValueTreeState::ParameterLayout);

    // Every parameter but the product's knobs, which go before them.
    static void addDrumParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, const DrumMachineInfo&);

    // Audio thread, from the product's hooks of the same names.
    template <typename Engine, typename Settings>
    void readPanelInto (Engine& engine, Settings s)
    {
        readSettings (s, engine.transport().isMidiClockActive());
        engine.sequencer().selectPattern (selectedPattern());
        allSongs.play (engine.sequencer(), isOn (playSong) ? choiceIn (song, DrumSongs::maxSongs) : -1, firstBar.load (std::memory_order_relaxed));
        engine.setSettings (s);
        pollPresses ([&engine] (int) { engine.fill(); });
        for (int hard = 0; hard < numStrengths; ++hard)
            if (const auto struck = pads[(size_t) hard].exchange (0, std::memory_order_relaxed); struck != 0)
                for (int v = 0; v < info.numVoices; ++v)
                    if ((struck >> v & 1u) != 0)
                        engine.play (v, hard == loud ? 1.0f : hard == soft ? softVelocity : 0.28f); // -22 dB, as the loudness is its square
    }
    template <typename Engine>
    static void sendMidiTo (Engine& engine, const juce::MidiMessage& m)
    {
        if (m.isNoteOn())            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); // a drum rings until its memory ends, so note-offs mean nothing
        else if (m.isMidiClock())    engine.transport().midiClockPulse();
        else if (m.isMidiStart())    engine.midiStart();
        else if (m.isMidiContinue()) engine.transport().midiContinue();
        else if (m.isMidiStop())     engine.transport().midiStop();
    }
    template <typename Engine>
    void publish (Engine& engine) noexcept
    {
        stepView.store (engine.playingStep(), std::memory_order_relaxed);
        patternView.store (engine.sequencer().playingPattern(), std::memory_order_relaxed);
        barView.store (engine.playingStep() < 0 ? -1 : engine.sequencer().playingSongPart(), std::memory_order_relaxed);
        sendView.store (engine.sentLevel() > 0.01f, std::memory_order_relaxed);
        fillView.store (engine.isFilling(), std::memory_order_relaxed);
        midiClockView.store (engine.transport().isMidiClockActive(), std::memory_order_relaxed);
    }

private:
    static bool isOn (const std::atomic<float>* p) noexcept { return p->load() > 0.5f; }
    static int choiceIn (const std::atomic<float>* p, int count) noexcept { return juce::jlimit (0, count - 1, juce::roundToInt (p->load())); }

    template <typename Settings>
    void readSettings (Settings& s, bool midiClock) noexcept
    {
        for (size_t i = 0; i < knobParameters.size(); ++i)
            s.knobs[i] = knobParameters[i]->load();
        s.hostSync = isOn (hostSync) && canSyncToHost();
        s.run = mayRun (isOn (run), midiClock);
        s.recording = isOn (record);
        s.click = click != nullptr && isOn (click);
        s.filterOn = filterOn != nullptr && isOn (filterOn);
        s.highPass = highPass != nullptr && isOn (highPass);
        s.trigger = isOn (trigger);
        s.chosen = choiceIn (chosenVoice, info.numVoices);
        const auto repeats = [] (const std::atomic<float>* p) { const int choice = choiceIn (p, 5); return choice == 0 ? 0 : 1 << (choice - 1); };
        s.stepRepeat = repeats (stepRepeat);
        s.noteRepeat = repeats (noteRepeat);
        for (size_t c = 0; c < channelSwitches.size(); ++c)
        {
            s.muted |= (isOn (channelSwitches[c].mute) ? 1u : 0u) << c;
            s.soloed |= (isOn (channelSwitches[c].solo) ? 1u : 0u) << c;
            s.sent |= (channelSwitches[c].send != nullptr && isOn (channelSwitches[c].send) ? 1u : 0u) << c;
        }
    }

    const DrumMachineInfo info;
    std::vector<std::atomic<float>*> knobParameters;
    struct ChannelSwitches { std::atomic<float>*mute, *solo, *send; };
    std::vector<ChannelSwitches> channelSwitches;
    std::atomic<float>*patternChoice = nullptr, *run = nullptr, *hostSync = nullptr, *record = nullptr, *click = nullptr, *chosenVoice = nullptr,
        *filterOn = nullptr, *highPass = nullptr, *trigger = nullptr, *stepRepeat = nullptr, *noteRepeat = nullptr, *song = nullptr, *playSong = nullptr;
    std::array<std::atomic<std::uint32_t>, numStrengths> pads {}; // clicked since the last block, a bit for each voice
    DrumSongs allSongs;
    std::atomic<int> stepView { -1 }, patternView { 0 }, barView { -1 }, firstBar { 0 };
    std::atomic<bool> sendView { false }, fillView { false }, midiClockView { false };
};
} // namespace omega
