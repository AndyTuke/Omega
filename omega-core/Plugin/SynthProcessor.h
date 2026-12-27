#pragma once

#include "Plugin/FactoryPreset.h"
#include "Plugin/KnobSpec.h"
#include "Plugin/ProcessorBase.h"

#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>

#include <juce_dsp/juce_dsp.h>

#include <memory>
#include <vector>

namespace omega
{
// The shared shell of a patchable synth: the host's parameters in, one oversampled sound out, mono or
// stereo (isStereo).
// A product supplies its engine through five hooks and a parameter layout built with the helpers
// below; this class does everything else the audio thread needs:
//   - runs the engine at twice the host rate (folding, saturation and audio-rate patching alias),
//   - splits the block at each MIDI event so a note acts at its exact sample,
//   - feeds the cable parameters into the patch bay and notices panel buttons being pressed,
//   - applies factory presets from a plain table.
class SynthProcessor : public ProcessorBase
{
public:
    SynthProcessor (const ProductInfo&, const juce::Identifier& stateType, juce::AudioProcessorValueTreeState::ParameterLayout layout);

    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    juce::StringArray getFactoryPresetNames() const override;
    void applyFactoryPreset (int index) override;

    // --- Parameter layout helpers (static: the layout is built before the processor exists) ---
    static void addKnobParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, const KnobSpec* specs, int count);
    static void addToggle (juce::AudioProcessorValueTreeState::ParameterLayout&, const char* id, const char* name, bool defaultOn);
    static void addChoice (juce::AudioProcessorValueTreeState::ParameterLayout&, const char* id, const char* name,
                           const juce::StringArray& choices, int defaultChoice);
    // One "cable.<lead id>" choice for each cable an input can take (PatchBay::leadId).
    static void addCableParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, const PatchBay&);

    // --- Engine interface: how processBlock drives the engine, and how Omega Rack drives it instead ---
    // Every Omega engine runs at this multiple of the host rate (a family rule: the rack runs all of
    // its instruments in lockstep at one rate).
    static constexpr int kEngineOversampling = 2;

    // Everything prepareToPlay does except the oversampler and buffers, which belong to whoever
    // decimates: this plugin's processBlock, or the rack. Off the audio thread.
    void prepareLockstep (double hostSampleRate, int maxBlockSize);

    // Once per block, before any sample: the panel into the engine, and the host's transport. While a
    // preset loads the panel is left alone until the sound has faded out, then taken all at once.
    void beginBlock (int numSamples);
    // One engine-rate sample with those fades: what a listener hears.
    StereoSample nextSample() noexcept { return tickEngine() * outputFade.next (! waitingForSilence && ! leaving); }
    virtual StereoSample tickEngine() noexcept = 0;          // one engine-rate sample, unfaded
    // True for an instrument whose two sides can differ. Never changes: a mono one is decimated once, not twice.
    virtual bool isStereo() const noexcept { return false; }
    virtual void handleMidi (const juce::MidiMessage&) = 0;  // at its sample position
    virtual void endBlock() {}                               // publish what the panel shows
    virtual PatchBay& patchBay() noexcept = 0;               // the engine's jacks, for cables from outside
    // False for an instrument whose panel has no sockets (the LmDrum): it has no cable parameters, and
    // Omega Rack neither shows its jacks nor lets a cable reach them.
    bool hasSockets() const noexcept { return ! cables.empty(); }

    // Omega Rack swapping an instrument while it plays (audio thread): the old one fades out before it
    // goes, the new one fades in.
    void fadeOutToLeave() noexcept { leaving = true; }
    void fadeIn() noexcept { outputFade.startFromOff(); }
    // --- Playing. No instrument starts by itself when it is loaded: a new one is stopped, a preset leaves it as it
    // was, and a project saved while playing waits for the clock it follows, or for the owner's press.
    bool runIsOn() const noexcept { return runSwitch != nullptr && runSwitch->load() > 0.5f && ! heldSinceLoad.load(); }
    void toggleRun();      // the panel's RUN, for an instrument with the "run" parameter
    void startSequencer(); // the same, never stopping it; works on every instrument

    bool isSilenced() const noexcept { return outputFade.isOff(); }

protected:
    void releaseHeldNotes() noexcept override
    {
        for (int channel = 1; channel <= 16; ++channel)
            handleMidi (juce::MidiMessage::allNotesOff (channel));
    }

    // Called when the sample rate is known: the engine runs at kEngineOversampling times the host rate.
    virtual void prepareEngine (double engineSampleRate) = 0;

    // Read the parameters, cables, button presses and any loaded pattern into the engine.
    virtual void readPanel() = 0;
    virtual void setHostTransport (double ppq, double bpm, bool playing) noexcept = 0;

    virtual const std::vector<FactoryPreset>& presetTable() const = 0;
    virtual void applyPresetExtras (const FactoryPreset&) {} // pattern data and the like

    // Cached once for the audio thread.
    void cacheCableParameters (const PatchBay&);
    void applyCables (PatchBay&) const;
    std::atomic<float>* cacheButton (const char* id);
    template <typename OnPress>
    void pollPresses (OnPress&& onPress) noexcept
    {
        for (size_t i = 0; i < buttons.size(); ++i)
        {
            const bool on = buttons[i]->load() > 0.5f;
            if (on && ! buttonWasOn[i])
                onPress ((int) i);
            buttonWasOn[i] = on;
        }
    }
    void syncButtons() noexcept; // a button already on when playback starts is not a new press

    // Audio thread, in readPanel. `followsClock`: the steps come from the host, MIDI clock or a sync pulse, so a running
    // sequencer waits for those. The first is for the "run" parameter, the second for an engine that keeps its own state.
    bool mayRun (bool runOn, bool followsClock) noexcept;
    bool runningAfterLoad (bool runningNow, bool followsClock) noexcept;
    void publishRunning (bool running) noexcept { runningView.store (running, std::memory_order_relaxed); }
    void writeRunning (juce::ValueTree& state) const { state.setProperty (runningProperty, runningView.load() ? 1 : 0, nullptr); }
    void readRunning (const juce::ValueTree& state);

    bool getHostTransport (double& ppq, double& bpm, bool& playing) const;

private:
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> silence, decimated;

    std::atomic<float>* runSwitch = nullptr;
    std::atomic<bool> heldSinceLoad { false }, startPressed { false }, runningView { false };
    enum RunRequest { none = -1, stopped, asSaved };
    std::atomic<int> runRequest { none };
    bool hostIsPlaying = false, wasRunning = false; // audio thread
    std::uint32_t loadsSeenByRun = 0;

    bool panelMayChange() noexcept;
    SwitchFade outputFade;
    bool justPrepared = true, waitingForSilence = false, leaving = false;
    std::uint32_t loadsTaken = 0; // of loadsFinished, those the engine is playing

    // One piece of a host block, at most the prepared block size long, starting at `start`.
    void processChunk (juce::AudioBuffer<float>&, int start, int numSamples, const juce::MidiBuffer&) noexcept;
    std::vector<std::atomic<float>*> cables, buttons;
    std::vector<bool> buttonWasOn;
};
} // namespace omega
