#pragma once

#include <Persistence/StateHandOff.h>
#include <Plugin/SynthProcessor.h>
#include <Sequencer/ActionQueue.h>
#include <Sequencer/KeyMove.h>

namespace omega
{
// The shell of a machine whose keys write a memory of its own, such as patterns and songs: the window's keys and MIDI go to
// the engine, which plays by itself or with the host, and its memory is kept in the project under memoryProperty.
template <typename Engine, typename Settings, typename Memory, typename Key>
class RecorderProcessor : public SynthProcessor
{
public:
    PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    juce::StringArray playersOwn() const override { return { memoryProperty.toString() }; }
    void writeExtraState (juce::ValueTree& state) const override
    {
        writeRunning (state);
        memory.write (state, memoryProperty);
    }
    void readExtraState (const juce::ValueTree& state) override
    {
        readRunning (state);
        memory.read (state, memoryProperty, [] (Memory& loaded) { return loaded.repair(); });
    }

    // The window: a key goes down or up. together: with the other key it belongs with, for which a mouse has no finger.
    void keyMoved (Key key, bool down, bool together, int velocity = 127) noexcept { keysMoved.push ({ (std::uint8_t) key, down, together, (std::uint8_t) velocity }); }

protected:
    RecorderProcessor (const ProductInfo& info, const juce::Identifier& stateType, const juce::Identifier& property,
                       juce::AudioProcessorValueTreeState::ParameterLayout layout)
        : SynthProcessor (info, stateType, std::move (layout)), memoryProperty (property) {}
    // For one that also listens: an input by this name.
    RecorderProcessor (const ProductInfo& info, const juce::Identifier& stateType, const juce::Identifier& property,
                       juce::AudioProcessorValueTreeState::ParameterLayout layout, const juce::String& inputName, const juce::StringArray& soundNames = {})
        : SynthProcessor (info, stateType, std::move (layout), inputName, soundNames), memoryProperty (property) {}

    // At the end of the product's constructor.
    void finish()
    {
        engine.setRunning (false, true);
        memory.startWith (engine.memory());
        publish();
        captureDefaultState();
    }

    virtual Settings readSettings() const = 0;
    virtual void publish() noexcept = 0; // what the window shows

    void prepareEngine (double engineSampleRate) override
    {
        engine.prepare (engineSampleRate);
        memory.prepare();
    }
    void readPanel() override
    {
        memory.exchange ([this] (const Memory& loaded) { engine.setMemory (loaded); }, [this]() -> const Memory& { return engine.memory(); }, [this] { return engine.editCounter(); });
        engine.setSettings (readSettings());
        engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
        applyCables (engine.patchBay());
        KeyMove k;
        while (keysMoved.pop (k))
        {
            if (! k.down)
                engine.releaseKey ((Key) k.key);
            else if constexpr (requires { engine.pressKey ((Key) k.key, k.together, 1.0f); })
                engine.pressKey ((Key) k.key, k.together, (float) k.velocity / 127.0f);
            else
                engine.pressKey ((Key) k.key, k.together);
        }
    }
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    StereoSample tickEngine() noexcept override
    {
        const float v = engine.tick();
        return { v, v };
    }
    void handleMidi (const juce::MidiMessage& m) override
    {
        if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
        else if (m.isNoteOn())
        {
            if constexpr (requires { engine.noteOn (0, 1.0f); })
                engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else
                engine.noteOn (m.getNoteNumber());
        }
        else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
        else if (m.isMidiClock())                   engine.midiClockPulse();
        else if (m.isMidiStart())                   engine.midiStart();
        else if (m.isMidiContinue())                engine.midiContinue();
        else if (m.isMidiStop())                    engine.midiStop();
    }
    void endBlock() override
    {
        publish();
        publishRunning (engine.isSwitchedOn());
    }

    Engine engine;

private:
    const juce::Identifier memoryProperty;
    StateHandOff<Memory> memory;
    ActionQueue<KeyMove> keysMoved;
};
} // namespace omega
