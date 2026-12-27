#include "Plugin/Mother32Processor.h"
#include "Plugin/Mother32FactoryPresets.h"
#include "UI/Mother32Editor.h"

#include <cstring>

namespace omega::mother32
{
namespace
{
const juce::Identifier stateType { "OmegaMother32" };
const juce::Identifier sequencerProperty { "sequencerState" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };

struct ButtonName { PanelButton button; const char* id; const char* name; };
constexpr ButtonName buttonNames[] =
{
    { PanelButton::runStop, "btnRunStop", "Run/Stop (press)" }, { PanelButton::reset, "btnReset", "Reset (press)" },
    { PanelButton::pattern, "btnPattern", "Pattern (press)" }, { PanelButton::kbMode, "btnKb", "KB Mode (press)" },
    { PanelButton::stepMode, "btnStep", "Step Mode (press)" }, { PanelButton::page1, "btnPage1", "Page 1 (press)" },
    { PanelButton::page2, "btnPage2", "Page 2 (press)" }, { PanelButton::page3, "btnPage3", "Page 3 (press)" },
    { PanelButton::page4, "btnPage4", "Page 4 (press)" }, { PanelButton::setEnd, "btnSetEnd", "Set End (press)" },
    { PanelButton::step1, "btnStep1", "Step 1 (press)" }, { PanelButton::step2, "btnStep2", "Step 2 (press)" },
    { PanelButton::step3, "btnStep3", "Step 3 (press)" }, { PanelButton::step4, "btnStep4", "Step 4 (press)" },
    { PanelButton::step5, "btnStep5", "Step 5 (press)" }, { PanelButton::step6, "btnStep6", "Step 6 (press)" },
    { PanelButton::step7, "btnStep7", "Step 7 (press)" }, { PanelButton::step8, "btnStep8", "Step 8 (press)" },
    { PanelButton::noteUp, "btnNoteUp", "Note Up (press)" }, { PanelButton::noteDown, "btnNoteDown", "Note Down (press)" },
    { PanelButton::gateUp, "btnGateUp", "Gate Up (press)" }, { PanelButton::gateDown, "btnGateDown", "Gate Down (press)" },
    { PanelButton::ratchetUp, "btnRatchetUp", "Ratchet Up (press)" }, { PanelButton::ratchetDown, "btnRatchetDown", "Ratchet Down (press)" },
    { PanelButton::glide, "btnGlide", "Step Glide (press)" }, { PanelButton::accent, "btnAccent", "Step Accent (press)" },
    { PanelButton::rest, "btnRest", "Step Rest (press)" },
};
static_assert (sizeof (buttonNames) / sizeof (buttonNames[0]) == (size_t) PanelButton::numButtons);
} // namespace

const char* buttonId (PanelButton button) noexcept
{
    return buttonNames[(size_t) button].id;
}

juce::AudioProcessorValueTreeState::ParameterLayout Mother32Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    addChoice (layout, "vcoWave", "VCO Wave", { "Saw", "Pulse" }, 0);
    addChoice (layout, "vcoModSource", "VCO Mod Source", { "LFO", "EG" }, 0);
    addChoice (layout, "vcoModDest", "VCO Mod Dest", { "Frequency", "Pulse Width" }, 0);
    addChoice (layout, "vcfMode", "VCF Mode", { "Low Pass", "High Pass" }, 0);
    addChoice (layout, "vcfModSource", "VCF Mod Source", { "LFO", "EG" }, 1);
    addChoice (layout, "vcfModPolarity", "VCF Mod Polarity", { "Positive", "Negative" }, 0);
    addChoice (layout, "lfoWave", "LFO Wave", { "Triangle", "Square" }, 0);
    addChoice (layout, "sustain", "EG Sustain", { "Off", "On" }, 0);
    addChoice (layout, "vcaMode", "VCA Mode", { "EG", "On" }, 0);
    addChoice (layout, "tempoInput", "Tempo Jack Takes", { "CV", "Clock" }, 0);
    juce::StringArray assigns;
    for (const auto* name : assignNames)
        assigns.add (name);
    addChoice (layout, "assign", "Assign Output", assigns, 0);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "smooth", "Smooth Envelopes", true);
    addChoice (layout, "hostSteps", "Host Steps Per Quarter", { "1", "2", "4", "8" }, 2);
    addToggle (layout, "shift", "Shift (hold)", false);
    addToggle (layout, "hold", "Hold (hold)", false);
    for (const auto& b : buttonNames)
        addToggle (layout, b.id, b.name, false);

    addCableParameters (layout, Mother32Engine::makePatchBay());
    return layout;
}

Mother32Processor::Mother32Processor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));

    vcoWave = parameterPointer ("vcoWave");
    vcoModSource = parameterPointer ("vcoModSource");
    vcoModDest = parameterPointer ("vcoModDest");
    vcfMode = parameterPointer ("vcfMode");
    vcfModSource = parameterPointer ("vcfModSource");
    vcfModPolarity = parameterPointer ("vcfModPolarity");
    lfoWave = parameterPointer ("lfoWave");
    sustain = parameterPointer ("sustain");
    vcaMode = parameterPointer ("vcaMode");
    tempoInput = parameterPointer ("tempoInput");
    assign = parameterPointer ("assign");
    hostSync = parameterPointer ("hostSync");
    smooth = parameterPointer ("smooth");
    hostSteps = parameterPointer ("hostSteps");
    shift = parameterPointer ("shift");
    holdButton = parameterPointer ("hold");

    // Cached in PanelButton order, so a press index is the button.
    for (const auto& b : buttonNames)
        cacheButton (b.id);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* Mother32Processor::createEditor()
{
    return new Mother32Editor (*this);
}

const std::vector<omega::FactoryPreset>& Mother32Processor::presetTable() const
{
    return factoryPresets();
}

void Mother32Processor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    publishedEdits = ~0u;
}

Settings Mother32Processor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.vcoPulse = vcoWave->load() > 0.5f;
    s.vcoModEg = vcoModSource->load() > 0.5f;
    s.vcoModPulseWidth = vcoModDest->load() > 0.5f;
    s.highPass = vcfMode->load() > 0.5f;
    s.vcfModEg = vcfModSource->load() > 0.5f;
    s.vcfModNegative = vcfModPolarity->load() > 0.5f;
    s.lfoSquare = lfoWave->load() > 0.5f;
    s.sustain = sustain->load() > 0.5f;
    s.vcaOn = vcaMode->load() > 0.5f;
    s.clockInput = tempoInput->load() > 0.5f;
    s.assignMode = juce::jlimit (0, 15, (int) assign->load());
    s.holdButton = holdButton->load() > 0.5f;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.smooth = smooth->load() > 0.5f;
    s.hostPulsesPerQuarter = hostStepChoices[juce::jlimit (0, 3, (int) hostSteps->load())];
    return s;
}

void Mother32Processor::readPanel()
{
    exchangeSequencerState();
    const auto settings = readSettings();
    engine.setSettings (settings);
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    const bool shifted = shift->load() > 0.5f;
    pollPresses ([this, shifted] (int button) { engine.press ((PanelButton) button, shifted); });
}

void Mother32Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        engine.allNotesOff();
        return;
    }
    if (m.isNoteOn())                   engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())             engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())          engine.setMidiControl (MidiValue::midiBend, (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure())     engine.setMidiControl (MidiValue::midiPressure, (float) m.getChannelPressureValue() / 127.0f);
    else if (m.isController())
    {
        const float v = (float) m.getControllerValue() / 127.0f;
        switch (m.getControllerNumber())
        {
            case 1:  engine.setMidiControl (MidiValue::midiCc1, v); break;
            case 2:  engine.setMidiControl (MidiValue::midiCc2, v); break;
            case 4:  engine.setMidiControl (MidiValue::midiCc4, v); break;
            case 7:  engine.setMidiControl (MidiValue::midiCc7, v); break;
            default: break;
        }
    }
    else if (m.isMidiClock())           engine.midiClockPulse();
    else if (m.isMidiStart())           engine.midiStart();
    else if (m.isMidiContinue())        engine.midiContinue();
    else if (m.isMidiStop())            engine.midiStop();
}

void Mother32Processor::endBlock()
{
    view0.store (engine.viewWord0(), std::memory_order_relaxed);
    view1.store (engine.viewWord1(), std::memory_order_relaxed);
    lfoView.store (engine.lfoIsPositive(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
    midiClockView.store (engine.isMidiClockActive(), std::memory_order_relaxed);
}

// Hand a loaded pattern to the engine and publish the current one for saving, without ever waiting.
void Mother32Processor::exchangeSequencerState()
{
    const juce::SpinLock::ScopedTryLockType lock (stateLock);
    if (! lock.isLocked())
        return;

    if (hasIncomingState)
    {
        engine.setSequencerState (incomingState);
        hasIncomingState = false;
        publishedEdits = engine.editCounter();
    }
    else if (engine.editCounter() != publishedEdits)
    {
        publishedState = engine.sequencerState();   // 64 patterns: only copied when something was edited
        publishedEdits = engine.editCounter();
    }
}

void Mother32Processor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    SequencerState copy;
    {
        const juce::SpinLock::ScopedLockType lock (stateLock);
        copy = publishedState;
    }
    state.setProperty (sequencerProperty, juce::MemoryBlock (&copy, sizeof (copy)).toBase64Encoding(), nullptr);
}

void Mother32Processor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    juce::MemoryBlock block;
    if (! block.fromBase64Encoding (state.getProperty (sequencerProperty).toString()) || block.getSize() != sizeof (SequencerState))
        return; // an older or foreign state: keep the pattern we have

    SequencerState loaded;
    std::memcpy (&loaded, block.getData(), sizeof (loaded));
    if (loaded.version != 1)
        return;

    const juce::SpinLock::ScopedLockType lock (stateLock);
    incomingState = loaded;
    publishedState = loaded;
    hasIncomingState = true;
}
} // namespace omega::mother32
