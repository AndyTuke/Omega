#include "Plugin/DrumtraksProcessor.h"
#include "Plugin/DrumtraksFactoryPresets.h"
#include "UI/DrumtraksEditor.h"

namespace omega::drumtraks
{
namespace
{
const juce::Identifier stateType { "OmegaDrumtraks" };
const juce::Identifier patternsProperty { "patterns" };

// Where each part of the View is in its word, after the display's four characters.
constexpr int lampsAt = 32, playsAt = lampsAt + (int) numFunctions, blinksAt = playsAt + 1, songTempoAt = blinksAt + 1, drumAt = songTempoAt + 1;
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout DrumtraksProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addToggle (layout, hostSyncId, "Sync To Host", true);
    return layout;
}

DrumtraksProcessor::DrumtraksProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    hostSync = parameterPointer (hostSyncId);
    engine.setRunning (false, true);
    patterns.startWith (engine.memory());
    publish();
    captureDefaultState();
}

juce::AudioProcessorEditor* DrumtraksProcessor::createEditor() { return new DrumtraksEditor (*this); }
const std::vector<omega::FactoryPreset>& DrumtraksProcessor::presetTable() const { return factoryPresets(); }

void DrumtraksProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    patterns.prepare();
}

Settings DrumtraksProcessor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    return s;
}

void DrumtraksProcessor::readPanel()
{
    patterns.exchange ([this] (const Memory& loaded) { engine.setMemory (loaded); }, [this]() -> const Memory& { return engine.memory(); }, [this] { return engine.editCounter(); });
    engine.setSettings (readSettings());
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    KeyMove k;
    while (keysMoved.pop (k))
        k.down ? engine.pressKey ((Key) k.key, k.together) : engine.releaseKey ((Key) k.key);
}

void DrumtraksProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isMidiClock())                   engine.midiClockPulse();
    else if (m.isMidiStart())                   engine.midiStart();
    else if (m.isMidiContinue())                engine.midiContinue();
    else if (m.isMidiStop())                    engine.midiStop();
}

void DrumtraksProcessor::endBlock()
{
    publish();
    publishRunning (engine.isSwitchedOn());
}

void DrumtraksProcessor::publish() noexcept
{
    const auto d = engine.display();
    std::uint64_t v = 0;
    for (size_t i = 0; i < d.size(); ++i)
        v |= (std::uint64_t) (std::uint8_t) d[i] << (8 * i);
    const auto put = [&v] (std::uint64_t what, int at) { v |= what << at; };
    put (engine.lamps(), lampsAt);
    put (engine.isPlaying(), playsAt);
    put (engine.isBlinking(), blinksAt);
    put (engine.setsSongTempo(), songTempoAt);
    put ((std::uint64_t) engine.chosenDrum(), drumAt);
    seen.store (v, std::memory_order_relaxed);
    place.store (engine.isPlaying() ? engine.song().pattern() << 16 | (engine.song().tick() & 0xffff) : -1, std::memory_order_relaxed);
}

View DrumtraksProcessor::view() const noexcept
{
    const auto v = seen.load (std::memory_order_relaxed);
    const auto bit = [v] (int i) { return (v >> i & 1) != 0; };
    View s;
    for (size_t i = 0; i < s.display.size(); ++i)
        s.display[i] = (char) (v >> (8 * i) & 0xff);
    s.lamps = (std::uint32_t) (v >> lampsAt) & ((1u << numFunctions) - 1);
    s.plays = bit (playsAt);
    s.blinks = bit (blinksAt);
    s.setsSongTempo = bit (songTempoAt);
    s.chosenDrum = (int) (v >> drumAt & 15);
    return s;
}

void DrumtraksProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    patterns.write (state, patternsProperty);
}

void DrumtraksProcessor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    patterns.read (state, patternsProperty, [] (Memory& loaded) { return loaded.repair(); });
}
} // namespace omega::drumtraks
