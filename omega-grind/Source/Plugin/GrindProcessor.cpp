#include "Plugin/GrindProcessor.h"
#include "Plugin/GrindFactoryPresets.h"
#include "UI/GrindEditor.h"

namespace omega::grind
{
namespace
{
const juce::Identifier stateType { "OmegaGrind" };
const juce::Identifier patternsProperty { "patterns" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };

struct ButtonName { const char *id, *name; };
constexpr ButtonName buttonNames[(size_t) PanelButton::numButtons] =
{
    { "btnPlay", "Play/Stop (press)" }, { "btnReset", "Reset / Accent (press)" }, { "hold", "Hold / Rest (hold)" }, { "btnSetEnd", "Set End (press)" },
    { "btnPage", "Page (press)" }, { "btnLeft", "Left (press)" }, { "btnRight", "Right (press)" }, { "btnRecord", "Record (press)" },
    { "btnGateUp", "Step Gate Up (press)" }, { "btnGateDown", "Step Gate Down (press)" }, { "btnRatchetUp", "Step Ratchet Up (press)" },
    { "btnRatchetDown", "Step Ratchet Down (press)" }, { "btnGlide", "Step Glide (press)" }, { "btnClear", "Clear Pattern (press)" },
};
} // namespace

const char* buttonId (PanelButton b) noexcept { return buttonNames[(size_t) b].id; }
juce::String keyId (int key) { return "key" + juce::String (key + 1); }

juce::AudioProcessorValueTreeState::ParameterLayout GrindProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    for (int c = 0; c < numChoices; ++c)
    {
        const auto& spec = choiceSpecs[c];
        juce::StringArray names;
        for (int i = 0; i < spec.count; ++i)
            names.add (c == Choice::model ? modelNames[i] : c == assign ? assignNames[i] : spec.labels[i]);
        addChoice (layout, spec.id, spec.name, names, spec.initially);
    }
    juce::StringArray places;
    for (int i = 0; i < NotePatternMemory::count; ++i)
        places.add (juce::String (i / 8 + 1) + "-" + juce::String (i % 8 + 1));
    addChoice (layout, ids::pattern, "Pattern", places, 0);
    addToggle (layout, ids::shift, "Shift", false);
    for (const auto& b : buttonNames)
        addToggle (layout, b.id, b.name, false);
    for (int k = 0; k < numKeys; ++k)
        addToggle (layout, keyId (k).toRawUTF8(), ("Key " + juce::String (k + 1) + " (hold)").toRawUTF8(), false);
    addCableParameters (layout, GrindEngine::makePatchBay());
    return layout;
}

GrindProcessor::GrindProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        choiceParameters[i] = parameterPointer (choiceSpecs[i].id);
    for (int k = 0; k < numKeys; ++k)
        keyParameters[(size_t) k] = parameterPointer (keyId (k));
    shift = parameterPointer (ids::shift);
    pattern = parameterPointer (ids::pattern);
    holdKey = parameterPointer (buttonId (PanelButton::hold));
    for (const auto& b : buttonNames) // in PanelButton's order, so a press's number is the button
        cacheButton (b.id);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    patterns.startWith (engine.memory());
    captureDefaultState();
}

juce::AudioProcessorEditor* GrindProcessor::createEditor() { return new GrindEditor (*this); }
const std::vector<omega::FactoryPreset>& GrindProcessor::presetTable() const { return factoryPresets(); }

void GrindProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    patterns.prepare();
}

void GrindProcessor::readPanel()
{
    patterns.exchange ([this] (const NotePatternMemory& m) { engine.setMemory (m); }, [this]() -> const NotePatternMemory& { return engine.memory(); },
                       [this] { return engine.editCounter(); });
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        s.choices[i] = juce::jlimit (0, choiceSpecs[i].count - 1, juce::roundToInt (choiceParameters[i]->load()));
    s.pattern = juce::jlimit (0, NotePatternMemory::count - 1, juce::roundToInt (pattern->load()));
    s.shift = shift->load() > 0.5f;
    s.holdKey = holdKey->load() > 0.5f && engine.panel().editStep < 0; // then it makes a rest instead
    for (size_t k = 0; k < keyParameters.size(); ++k)
        s.keys |= keyParameters[k]->load() > 0.5f ? 1u << k : 0u;
    double ppq = 0.0, bpm = 120.0;
    bool plays = false;
    getHostTransport (ppq, bpm, plays);
    s.hostSync = s.choices[hostSync] != 0 && canSyncToHost() && plays; // with the song stopped the arpeggiator has its own tempo
    s.hostPulsesPerQuarter = hostStepChoices[s.choices[hostSteps]];
    engine.setSettings (s);
    const bool midi = engine.isMidiClockActive();
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), midi), transportPlays (midi));
    applyCables (engine.patchBay());
    pollPresses ([this] (int button) { engine.press ((PanelButton) button); });
}

void GrindProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setMidiControl (midiBend, (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure())             engine.setMidiControl (midiPressure, (float) m.getChannelPressureValue() / 127.0f);
    else if (m.isController())
    {
        static constexpr std::pair<int, MidiValue> carried[] { { 1, midiCc1 }, { 2, midiCc2 }, { 4, midiCc4 }, { 7, midiCc7 } };
        for (const auto& [number, value] : carried)
            if (m.getControllerNumber() == number)
                engine.setMidiControl (value, (float) m.getControllerValue() / 127.0f);
    }
    else if (m.isMidiClock())                   engine.midiClockPulse();
    else if (m.isMidiStart())                   engine.midiStart();
    else if (m.isMidiContinue())                engine.midiContinue();
    else if (m.isMidiStop())                    engine.midiStop();
}

// Two words carry everything the panel shows; view() is their other end.
void GrindProcessor::endBlock()
{
    const auto& p = engine.panel();
    const auto& now = engine.memory().pattern();
    std::uint32_t steps = 0;
    for (int i = 0; i < 8; ++i)
        if (const int at = p.page * 8 + i; at < now.length && now.steps[(size_t) at].rest == 0)
            steps |= 1u << i;
    const auto flag = [] (bool on, int place) { return on ? 1u << place : 0u; };
    view0.store (steps | (std::uint32_t) p.page << 8 | (std::uint32_t) (engine.isRunning() ? engine.playStep() + 1 : 0) << 10 | (std::uint32_t) (p.editStep + 1) << 16
                 | flag (engine.isRunning(), 22) | flag (p.recording, 23) | flag (p.setEndArmed, 24) | flag (engine.lfoIsHigh(), 25) | flag (p.accentArmed, 26), std::memory_order_relaxed);
    const auto& s = now.steps[(size_t) std::max (0, p.editStep)];
    view1.store ((std::uint32_t) engine.modelPlaying() | (std::uint32_t) s.note << 5 | (std::uint32_t) s.gateLength << 12 | (std::uint32_t) s.ratchet << 16
                 | flag (s.rest != 0, 19) | flag (s.accent != 0, 20) | flag (s.glide != 0, 21) | (std::uint32_t) now.length << 22, std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}

GrindProcessor::View GrindProcessor::view() const noexcept
{
    const auto a = view0.load (std::memory_order_relaxed), b = view1.load (std::memory_order_relaxed);
    const auto bits = [] (std::uint32_t word, int from, int count) { return (int) (word >> from & ((1u << count) - 1u)); };
    View v {};
    v.stepsOn = (std::uint8_t) bits (a, 0, 8);
    v.page = (std::uint8_t) bits (a, 8, 2);
    v.playStep = (std::int8_t) (bits (a, 10, 6) - 1);
    v.editStep = (std::int8_t) (bits (a, 16, 6) - 1);
    v.running = bits (a, 22, 1) != 0;
    v.recording = bits (a, 23, 1) != 0;
    v.setEnd = bits (a, 24, 1) != 0;
    v.lfoHigh = bits (a, 25, 1) != 0;
    v.accentArmed = bits (a, 26, 1) != 0;
    v.model = (std::uint8_t) bits (b, 0, 5);
    v.step.note = (std::uint8_t) bits (b, 5, 7);
    v.step.gateLength = (std::uint8_t) bits (b, 12, 4);
    v.step.ratchet = (std::uint8_t) bits (b, 16, 3);
    v.step.rest = (std::uint8_t) bits (b, 19, 1);
    v.step.accent = (std::uint8_t) bits (b, 20, 1);
    v.step.glide = (std::uint8_t) bits (b, 21, 1);
    v.length = (std::uint8_t) bits (b, 22, 6);
    return v;
}

void GrindProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    patterns.write (state, patternsProperty);
}

void GrindProcessor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    patterns.read (state, patternsProperty, [] (NotePatternMemory& m)
    {
        m.makeSafe();
        return m.version == NotePatternMemory::currentVersion;
    });
}
} // namespace omega::grind
