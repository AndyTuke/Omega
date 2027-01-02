#pragma once

#include "Plugin/FactoryPreset.h"
#include "Plugin/KnobSpec.h"
#include "Plugin/ProcessorBase.h"

#include <Audio/SeparateOutputs.h>
#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <bitset>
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
    // For one that also listens: an input by this name. In a DAW it is a side input, off until it is used; the standalone app has it on.
    SynthProcessor (const ProductInfo&, const juce::Identifier& stateType, juce::AudioProcessorValueTreeState::ParameterLayout layout, const juce::String& inputName,
                    const juce::StringArray& soundNames = {});
    // For one of several sounds: an output for each by this name, off in the DAW until it is used (see SeparateOutputs).
    SynthProcessor (const ProductInfo&, const juce::Identifier& stateType, juce::AudioProcessorValueTreeState::ParameterLayout layout, const juce::StringArray& soundNames);
    int numSeparateOutputs() const noexcept override { return outputCount; }
    double followedTempo() const noexcept override { return tempoView.load (std::memory_order_relaxed); }
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return getBusCount (true) > 0 ? &sideInput : nullptr; }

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
    StereoSample nextSample() noexcept
    {
        const auto made = tickEngine();
        return made * (fadeNow = outputFade.next (! waitingForSilence && ! leaving));
    }
    virtual StereoSample tickEngine() noexcept = 0;          // one engine-rate sample, unfaded
    // True for an instrument whose two sides can differ. Never changes: a mono one is decimated once, not twice.
    virtual bool isStereo() const noexcept { return false; }
    virtual SeparateOutputs* separateSounds() noexcept { return nullptr; } // the engine's, for one made with soundNames
    // What comes in from outside, both sides together, at the engine's rate: once before each tickEngine, while there is any.
    virtual void takeInput (float) noexcept {}
    virtual void handleMidi (const juce::MidiMessage&) = 0;  // at its sample position
    virtual void handleLongMidi (const juce::uint8*, int) {} // SysEx, as it lies in the host's buffer: nothing is allocated
    virtual void endBlock() {}                               // publish what the panel shows
    virtual PatchBay& patchBay() noexcept = 0;               // the engine's jacks, for cables from outside
    // False for an instrument whose panel has no sockets (the LmDrum): it has no cable parameters, and
    // Omega Rack neither shows its jacks nor lets a cable reach them.
    bool hasSockets() const noexcept { return ! cables.empty(); }

    // Omega Rack swapping an instrument while it plays (audio thread): the old one fades out before it
    // goes, the new one fades in.
    void fadeOutToLeave() noexcept { leaving = true; }
    void fadeIn() noexcept { outputFade.startFromOff(); }
    // --- Playing. A plugin's play state is the DAW's: it plays while the DAW plays, from the step the song is on, also
    // when it is loaded into a song already playing. RUN silences it, and brings it back in place. With no DAW (the
    // standalone app) it is stopped until RUN is pressed, whatever was loaded. MIDI clock plays it in both.
    bool runIsOn() const noexcept { return playsNow.load(); } // for the "run" parameter: it plays now
    void toggleRun();      // the panel's RUN, for an instrument with the "run" parameter
    void stopSequencer();  // the same, never starting it. With the DAW stopped there is nothing to stop
    void startSequencer(); // the same, never stopping it; works on every instrument

    bool isSilenced() const noexcept { return outputFade.isOff(); }

protected:
    // Whether the panel is set to go by the DAW's tempo: the "hostSync" parameter, for most.
    virtual bool wantsHostTempo() const noexcept { return hostSyncSwitch != nullptr && hostSyncSwitch->load() > 0.5f; }

    void releaseHeldNotes() noexcept override
    {
        for (int channel = 1; channel <= 16; ++channel)
            handleMidi (juce::MidiMessage::allNotesOff (channel));
    }

    // From tickEngine: a note to whatever the host plays with this product's notes (its info says producesMidi), at this
    // sample. A note still sounding is ended when the plugin is bypassed.
    void sendNote (int channel, int note, bool on, int velocity = 100) noexcept;
    // Anything but a note, such as a controller; dropped when the block is nearly full.
    void sendControl (const juce::MidiMessage&) noexcept;
    void endSentNotes (juce::MidiBuffer&) noexcept override;

    // Called when the sample rate is known: the engine runs at kEngineOversampling times the host rate.
    virtual void prepareEngine (double engineSampleRate) = 0;

    // Read the parameters, cables, button presses and any loaded pattern into the engine.
    virtual void readPanel() = 0;
    // A preset or a project has just been read: a sequencer that counts its own way through the song goes back to the song's step.
    virtual void rejoinHost() noexcept {}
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

    // Audio thread, in readPanel. The first is for the "run" parameter. The other two are for an engine that keeps the
    // state of RUN itself: that state after a load, and whether the transport lets it play now.
    bool mayRun (bool runOn, bool midiClock) noexcept;
    bool runningAfterLoad (bool runningNow, bool midiClock) noexcept;
    bool transportPlays (bool midiClock) const noexcept { return ! hasHost || hostIsPlaying || midiClock; }
    void publishRunning (bool running) noexcept { runningView.store (running, std::memory_order_relaxed); }
    void writeRunning (juce::ValueTree& state) const { state.setProperty (runningProperty, runningView.load() ? 1 : 0, nullptr); }
    void readRunning (const juce::ValueTree& state);

    bool getHostTransport (double& ppq, double& bpm, bool& playing) const;

private:
    struct SideInput : juce::VST3ClientExtensions { bool getPluginHasMainInput() const override { return false; } } sideInput;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> heard, decimated; // heard: what comes in from outside, silence for most
    juce::MidiBuffer outgoing;
    static constexpr int outgoingRoom = 65536; // bytes, some seven thousand notes in one block
    std::array<std::bitset<128>, 16> sentNotes;
    int sampleNow = 0; // in the host's block

    // ---- The sounds' own outputs: bus n + 1 is sound n's
    static BusesProperties busesFor (const juce::String& inputName, const juce::StringArray& soundNames);
    const int outputCount;
    std::vector<std::unique_ptr<juce::dsp::Oversampling<float>>> soundDecimators; // none for an output that is off
    std::array<std::array<float*, 2>, SeparateOutputs::most> soundsHigh {};       // the chunk being made, at the engine's rate
    float fadeNow = 0.0f;
    bool isGiven (const juce::AudioBuffer<float>&, int bus) const;
    std::uint32_t soundsWithOutputs (const juce::AudioBuffer<float>&) const;
    std::uint32_t outputsNow = 0; // a bit for each sound whose output is made in this block

    std::atomic<float>* hostSyncSwitch = nullptr;
    std::atomic<double> tempoView { 0.0 };
    std::atomic<float>* runSwitch = nullptr;
    std::atomic<bool> startPressed { false }, playsNow { false }, runningView { true };
    enum RunRequest { none = -1, stopped, asSaved };
    std::atomic<int> runRequest { asSaved };
    bool hasHost = false, hostIsPlaying = false, wasRunning = false, heldSinceLoad = true; // audio thread
    std::uint32_t loadsSeenByRun = 0, loadsPlaced = 0;

    bool panelMayChange() noexcept;
    SwitchFade outputFade;
    bool justPrepared = true, waitingForSilence = false, leaving = false;
    bool endOldNotes = false; // notes sent before a prepare are ended in the first block after it
    std::uint32_t loadsTaken = 0; // of loadsFinished, those the engine is playing

    // One piece of a host block, at most the prepared block size long, starting at `start`.
    void processChunk (juce::AudioBuffer<float>&, int start, int numSamples, const juce::MidiBuffer&) noexcept;
    void bringDown (juce::dsp::Oversampling<float>&, juce::AudioBuffer<float>&, int bus, int start, int numSamples) noexcept;
    std::vector<std::atomic<float>*> cables, buttons;
    std::vector<bool> buttonWasOn;
};
} // namespace omega
