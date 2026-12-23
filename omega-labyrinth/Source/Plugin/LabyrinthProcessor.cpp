#include "Plugin/LabyrinthProcessor.h"
#include <Plugin/ToggleParameter.h>
#include "Plugin/LabyrinthFactoryPresets.h"
#include "UI/LabyrinthEditor.h"

#include <Sequencer/Quantizer.h>

#include <algorithm>
#include <cstring>

namespace omega::labyrinth
{
namespace
{
const juce::Identifier stateType { "OmegaLabyrinth" };
const juce::Identifier sequencerProperty { "sequencer" };

juce::String cableId (const JackDef& jack) { return "cable." + juce::String (jack.id); }

constexpr int hostStepChoices[] = { 1, 2, 4, 8 };

// The momentary buttons, in the order of Button; each is a bool parameter that counts as pressed
// when it goes from off to on.
struct ButtonSpec { const char* id; const char* name; Button button; };
constexpr ButtonSpec buttonSpecs[] =
{
    { "length1",      "SEQ1 Length (press)",   Button::length1 },
    { "length2",      "SEQ2 Length (press)",   Button::length2 },
    { "bitShift1",    "SEQ1 Bit Shift (press)", Button::bitShift1 },
    { "bitShift2",    "SEQ2 Bit Shift (press)", Button::bitShift2 },
    { "reset",        "Reset (press)",         Button::reset },
    { "advance",      "Advance (press, stopped)", Button::advance },
    { "bufferSave",   "Buffer Save (press)",   Button::bufferSave },
    { "bufferRecall", "Buffer Recall (press)", Button::bufferRecall },
    { "clearSeq",     "Clear Sequences (press)", Button::clear },
};
static_assert (std::size (buttonSpecs) == 9);

// How a knob's value reads in the host: frequencies in Hz or kHz, times in ms or s, the tempo in
// steps per second, and every plain amount as a percentage. One decimal place at most.
enum class Display { percent, bipolarPercent, hertz, seconds, perSecond };

Display displayOf (int knob, const KnobSpec& spec)
{
    switch (knob)
    {
        case vcoFreq: case modVcoFreq: case vcfCutoff: return Display::hertz;
        case eg1Decay: case eg2Decay:                  return Display::seconds;
        case tempo:                                    return Display::perSecond;
        default:                                       return spec.min < 0.0f ? Display::bipolarPercent : Display::percent;
    }
}

juce::String valueText (Display display, float v)
{
    switch (display)
    {
        case Display::percent:        return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        case Display::bipolarPercent: return (juce::roundToInt (v * 100.0f) > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%";
        // The unit and the decimals follow the value as shown, so text read back shows the same again.
        case Display::hertz:          return v >= 999.5f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (v, v < 99.95f ? 1 : 0) + " Hz";
        case Display::seconds:        return v < 0.9995f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 1) + " s";
        case Display::perSecond:      return juce::String (v, 1) + " /s";
    }
    return {};
}

// Typing a value back in: a number, with the unit the display shows (or none).
float valueFromText (Display display, const juce::String& text)
{
    const auto number = text.retainCharacters ("0123456789.-+").getFloatValue();
    const auto lower = text.toLowerCase();
    switch (display)
    {
        case Display::percent:
        case Display::bipolarPercent: return number / 100.0f;
        case Display::hertz:          return lower.contains ("khz") ? number * 1000.0f : number;
        case Display::seconds:        return lower.contains ("ms") ? number / 1000.0f : number;
        case Display::perSecond:      return number;
    }
    return number;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout LabyrinthProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int knob = 0; knob < numKnobs; ++knob)
    {
        const auto& spec = knobSpecs[(size_t) knob];
        juce::NormalisableRange<float> range (spec.min, spec.max);
        if (spec.taper == Taper::logarithmic)
            range.setSkewForCentre (std::sqrt (spec.min * spec.max));

        const auto display = displayOf (knob, spec);
        const auto attributes = juce::AudioParameterFloatAttributes()
                                    .withStringFromValueFunction ([display] (float v, int) { return valueText (display, v); })
                                    .withValueFromStringFunction ([display] (const juce::String& t) { return valueFromText (display, t); });
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { spec.id, 1 }, spec.name,
                                                                 range, spec.defaultValue, attributes));
    }

    juce::StringArray orders;
    for (auto* name : orderNames)
        orders.add (name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "order", 1 }, "Order", orders, 0));

    juce::StringArray scales;
    for (const auto& scale : scaleTable)
        scales.add (scale.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 }, "Quantizer Scale",
                                                              scales, (int) Scale::major));

    const auto addToggle = [&layout] (const char* id, const char* name, bool defaultOn)
    {
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { id, 1 }, name, defaultOn));
    };
    addToggle ("run", "Run / Stop", true);
    addToggle ("chain", "Chain Seq", false);
    addToggle ("trigger", "Trigger (hold)", false);
    addToggle ("bitFlip1", "SEQ1 Bit Flip (hold)", false);
    addToggle ("bitFlip2", "SEQ2 Bit Flip (hold)", false);
    addToggle ("unipolar", "CV Out Unipolar", false);
    addToggle ("hostSync", "Sync To Host", true);
    addToggle ("resetRecalls", "Reset Jack Recalls Buffer", false);
    addToggle ("drift", "Oscillator Drift", true);
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "hostSteps", 1 }, "Host Steps Per Quarter", juce::StringArray { "1", "2", "4", "8" }, 2));

    for (const auto& spec : buttonSpecs)
        addToggle (spec.id, spec.name, false);

    // One cable per patchable input: "Normalled" or any output jack.
    LabyrinthEngine probe;
    juce::StringArray cableChoices;
    for (const auto& name : probe.patchBay().cableChoiceNames())
        cableChoices.add (name);

    for (int i = 0; i < probe.patchBay().numInputs(); ++i)
    {
        const auto& jack = probe.patchBay().input (i);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { cableId (jack), 1 },
                                                                  juce::String (jack.label) + " cable", cableChoices, 0));
    }
    return layout;
}

LabyrinthProcessor::LabyrinthProcessor()
    : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));

    orderParameter = parameterPointer ("order");
    scaleParameter = parameterPointer ("scale");
    runParameter = parameterPointer ("run");
    chainParameter = parameterPointer ("chain");
    triggerParameter = parameterPointer ("trigger");
    bitFlipParameters = { parameterPointer ("bitFlip1"), parameterPointer ("bitFlip2") };
    unipolarParameter = parameterPointer ("unipolar");
    hostSyncParameter = parameterPointer ("hostSync");
    hostStepsParameter = parameterPointer ("hostSteps");
    resetRecallsParameter = parameterPointer ("resetRecalls");
    driftParameter = parameterPointer ("drift");

    // In the order of buttonSpecs, so a press's index names its button.
    for (const auto& spec : buttonSpecs)
        cacheButton (spec.id);

    cacheCableParameters (engine.patchBay());

    publishedState = engine.sequencerState();
    publishPanelView(); // so the lights show the starting pattern before the first block
    captureDefaultState();
}

juce::AudioProcessorEditor* LabyrinthProcessor::createEditor()
{
    return new LabyrinthEditor (*this);
}

Settings LabyrinthProcessor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();

    s.order = (Order) juce::jlimit (0, 2, (int) orderParameter->load());
    s.scale = juce::jlimit (0, (int) Scale::count - 1, (int) scaleParameter->load());
    s.run = runParameter->load() > 0.5f;
    s.chained = chainParameter->load() > 0.5f;
    s.triggerButton = triggerParameter->load() > 0.5f;
    s.bitFlipHeld = { bitFlipParameters[0]->load() > 0.5f, bitFlipParameters[1]->load() > 0.5f };
    s.unipolarCv = unipolarParameter->load() > 0.5f;
    s.hostSync = hostSyncParameter->load() > 0.5f && canSyncToHost();
    s.resetRecallsBuffer = resetRecallsParameter->load() > 0.5f;
    s.drift = driftParameter->load() > 0.5f;
    s.hostPulsesPerQuarter = hostStepChoices[juce::jlimit (0, 3, (int) hostStepsParameter->load())];
    return s;
}

// Hand a loaded pattern to the engine and publish the current one for saving, without ever waiting.
void LabyrinthProcessor::exchangeSequencerState()
{
    const juce::SpinLock::ScopedTryLockType lock (stateLock);
    if (! lock.isLocked())
        return;

    if (hasIncomingState)
    {
        engine.setSequencerState (incomingState);
        hasIncomingState = false;
    }
    publishedState = engine.sequencerState();
}

void LabyrinthProcessor::writeExtraState (juce::ValueTree& state) const
{
    SequencerState copy;
    {
        const juce::SpinLock::ScopedLockType lock (stateLock);
        copy = publishedState;
    }
    state.setProperty (sequencerProperty, juce::MemoryBlock (&copy, sizeof (copy)).toBase64Encoding(), nullptr);
}

void LabyrinthProcessor::readExtraState (const juce::ValueTree& state)
{
    juce::MemoryBlock block;
    if (! block.fromBase64Encoding (state.getProperty (sequencerProperty).toString()) || block.getSize() != sizeof (SequencerState))
        return; // an older or foreign state: keep the pattern we have

    SequencerState loaded;
    std::memcpy (&loaded, block.getData(), sizeof (loaded));
    if (loaded.version != 1)
        return;

    loadSequencerState (loaded);
}

void LabyrinthProcessor::loadSequencerState (const SequencerState& state)
{
    // Handed to the audio thread at its next block, the same way a project load is.
    const juce::SpinLock::ScopedLockType lock (stateLock);
    incomingState = state;
    publishedState = state;
    hasIncomingState = true;
}

// The shared table is not used: the Labyrinth's presets carry a pattern (see applyFactoryPreset).
const std::vector<omega::FactoryPreset>& LabyrinthProcessor::presetTable() const
{
    static const std::vector<omega::FactoryPreset> none;
    return none;
}

juce::StringArray LabyrinthProcessor::getFactoryPresetNames() const
{
    juce::StringArray names;
    for (const auto& preset : factoryPresets())
        names.add (preset.name);
    return names;
}

void LabyrinthProcessor::applyFactoryPreset (int index)
{
    const auto& all = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) all.size()))
        return;
    const auto& preset = all[(size_t) index];
    auto& state = getState();

    const auto set = [&state] (const juce::String& id, float normalised)
    {
        if (auto* p = state.getParameter (id))
            p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
    };
    const auto choose = [&state] (const juce::String& id, int choice)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id)))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
    };

    // A knob's travel is exactly the parameter's normalised value, whatever its taper.
    for (const auto& knob : preset.knobs)
        set (knob.id, knob.travel);
    choose ("order", preset.order);
    choose ("scale", preset.scale);
    set ("chain", preset.chained ? 1.0f : 0.0f);

    for (const auto& cable : preset.cables)
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter ("cable." + juce::String (cable.input))))
        {
            const int choice = p->choices.indexOf (cable.output);
            jassert (choice > 0); // every output a preset names must be in the cable list
            if (choice > 0)
                p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
        }

    // The pattern: the factory one's stored voltages, with the drawing's bits and lengths.
    GenerativeSequencers sequencers;
    auto pattern = sequencers.state();
    for (int bank = 0; bank < numSequencers; ++bank)
    {
        for (int step = 0; step < stepsPerBank; ++step)
            pattern.live.bits[(size_t) bank][(size_t) step] = preset.bits[(size_t) bank][step] == '1' ? 1 : 0;
        pattern.live.length[(size_t) bank] = preset.lengths[(size_t) bank];
    }
    pattern.live.chained = preset.chained ? 1 : 0;
    loadSequencerState (pattern);
}

void LabyrinthProcessor::beginBlock (int)
{
    exchangeSequencerState();

    engine.setSettings (readSettings());
    applyCables (engine.patchBay());
    pollPresses ([this] (int i) { engine.press (buttonSpecs[i].button); });

    double ppq = 0.0, bpm = 120.0;
    bool playing = false;
    if (getHostTransport (ppq, bpm, playing))
        engine.setHostTransport (ppq, bpm, playing);
}

void LabyrinthProcessor::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())            engine.noteOn (message.getNoteNumber());
    else if (message.isMidiClock())    engine.midiClockPulse();
    else if (message.isMidiStart())    engine.midiStart();
    else if (message.isMidiContinue()) engine.midiContinue();
    else if (message.isMidiStop())     engine.midiStop();
}

void LabyrinthProcessor::endBlock()
{
    exchangeSequencerState();
    publishPanelView();
}

void LabyrinthProcessor::publishPanelView() noexcept
{
    const auto& seq = engine.getSequencers();
    std::array<std::uint32_t, 2> words {};

    for (int bank = 0; bank < 2; ++bank)
    {
        const int length = seq.bankLength (bank);
        std::uint32_t bits = 0;
        for (int step = 0; step < length; ++step)
            if (seq.bankBit (bank, step))
                bits |= 1u << step;
        words[(size_t) bank] = bits | ((std::uint32_t) length << 24);
    }

    // A head is shown on the bank and step it falls on (chained, a head can sit in the other bank).
    for (int k = 0; k < 2; ++k)
    {
        int bank = 0, step = 0;
        seq.locate (k, seq.lastPlayed (k), bank, step);
        words[(size_t) bank] |= 1u << (8 + step);
        seq.locate (k, seq.writeHeadPosition (k), bank, step);
        words[(size_t) bank] |= 1u << (16 + step);
    }

    for (size_t i = 0; i < 2; ++i)
        bankViews[i].store (words[i], std::memory_order_relaxed);
    runningView.store (engine.isRunning(), std::memory_order_relaxed);
    midiClockView.store (engine.isMidiClockActive(), std::memory_order_relaxed);
}
} // namespace omega::labyrinth
