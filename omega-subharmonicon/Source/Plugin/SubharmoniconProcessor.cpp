#include "Plugin/SubharmoniconProcessor.h"
#include "Plugin/SubharmoniconFactoryPresets.h"
#include "UI/SubharmoniconEditor.h"

namespace omega::subharmonicon
{
namespace
{
const juce::Identifier stateType { "OmegaSubharmonicon" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };

const char* const assignIds[numSequencers][numAssigns] = { { "seq1Osc", "seq1Sub1", "seq1Sub2" }, { "seq2Osc", "seq2Sub1", "seq2Sub2" } };
const char* const assignNames[numSequencers][numAssigns] = { { "Seq 1 Assign Osc 1", "Seq 1 Assign Sub 1", "Seq 1 Assign Sub 2" },
                                                             { "Seq 2 Assign Osc 2", "Seq 2 Assign Sub 1", "Seq 2 Assign Sub 2" } };
const char* const rhythmIds[numRhythms][numSequencers] = { { "rhythm1Seq1", "rhythm1Seq2" }, { "rhythm2Seq1", "rhythm2Seq2" },
                                                           { "rhythm3Seq1", "rhythm3Seq2" }, { "rhythm4Seq1", "rhythm4Seq2" } };
const char* const rhythmNames[numRhythms][numSequencers] = { { "Rhythm 1 To Seq 1", "Rhythm 1 To Seq 2" }, { "Rhythm 2 To Seq 1", "Rhythm 2 To Seq 2" },
                                                             { "Rhythm 3 To Seq 1", "Rhythm 3 To Seq 2" }, { "Rhythm 4 To Seq 1", "Rhythm 4 To Seq 2" } };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout SubharmoniconProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    const Settings defaults;
    addChoice (layout, "wave1", "VCO 1 Wave", { "Square", "Square + Saw Subs", "Saw" }, 0);
    addChoice (layout, "wave2", "VCO 2 Wave", { "Square", "Square + Saw Subs", "Saw" }, 0);
    juce::StringArray tunings;
    for (const auto* name : tuningNames)
        tunings.add (name);
    addChoice (layout, "quantize", "Quantize", tunings, (int) Tuning::et12);
    addChoice (layout, "seqOct", "Seq Octave Range", { "+/-5", "+/-2", "+/-1" }, 1);
    addChoice (layout, "egMode", "EG", { "Off", "On", "Held" }, 1);

    for (int s = 0; s < numSequencers; ++s)
        for (int a = 0; a < numAssigns; ++a)
            addToggle (layout, assignIds[s][a], assignNames[s][a], defaults.assign[s][a]);
    for (int n = 0; n < numRhythms; ++n)
        for (int s = 0; s < numSequencers; ++s)
            addToggle (layout, rhythmIds[n][s], rhythmNames[n][s], defaults.rhythmTo[n][s]);

    addToggle (layout, "xorLogic", "Rhythm Logic XOR", false);
    addToggle (layout, "drift", "Oscillator Drift", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "smooth", "Smooth Envelopes", true);
    addChoice (layout, "hostSteps", "Host Steps Per Quarter", { "1", "2", "4", "8" }, 2);
    addToggle (layout, "play", "Play (press)", false);
    addToggle (layout, "next", "Next (press)", false);
    addToggle (layout, "reset", "Reset (hold)", false);
    addToggle (layout, "trigger", "Trigger (hold)", false);

    addCableParameters (layout, SubharmoniconEngine::makePatchBay());
    return layout;
}

SubharmoniconProcessor::SubharmoniconProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));

    wave1 = parameterPointer ("wave1");
    wave2 = parameterPointer ("wave2");
    quantize = parameterPointer ("quantize");
    seqOct = parameterPointer ("seqOct");
    egMode = parameterPointer ("egMode");
    triggerButton = parameterPointer ("trigger");
    resetButton = parameterPointer ("reset");
    xorLogic = parameterPointer ("xorLogic");
    drift = parameterPointer ("drift");
    hostSync = parameterPointer ("hostSync");
    smooth = parameterPointer ("smooth");
    hostSteps = parameterPointer ("hostSteps");
    for (int s = 0; s < numSequencers; ++s)
        for (int a = 0; a < numAssigns; ++a)
            assignParameters[s][a] = parameterPointer (assignIds[s][a]);
    for (int n = 0; n < numRhythms; ++n)
        for (int s = 0; s < numSequencers; ++s)
            rhythmParameters[n][s] = parameterPointer (rhythmIds[n][s]);

    cacheButton ("play");
    cacheButton ("next");
    cacheCableParameters (engine.patchBay());
    engine.setPlaying (false, true);
    captureDefaultState();
}

juce::AudioProcessorEditor* SubharmoniconProcessor::createEditor()
{
    return new SubharmoniconEditor (*this);
}

const std::vector<omega::FactoryPreset>& SubharmoniconProcessor::presetTable() const
{
    return factoryPresets();
}

void SubharmoniconProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
}

Settings SubharmoniconProcessor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.wave = { juce::jlimit (0, 2, (int) wave1->load()), juce::jlimit (0, 2, (int) wave2->load()) };
    s.tuning = (Tuning) juce::jlimit (0, 4, (int) quantize->load());
    s.seqOct = juce::jlimit (0, 2, (int) seqOct->load());
    s.egMode = juce::jlimit (0, 2, (int) egMode->load());
    for (int q = 0; q < numSequencers; ++q)
        for (int a = 0; a < numAssigns; ++a)
            s.assign[q][a] = assignParameters[q][a]->load() > 0.5f;
    for (int n = 0; n < numRhythms; ++n)
        for (int q = 0; q < numSequencers; ++q)
            s.rhythmTo[n][q] = rhythmParameters[n][q]->load() > 0.5f;
    s.triggerButton = triggerButton->load() > 0.5f;
    s.resetButton = resetButton->load() > 0.5f;
    s.xorLogic = xorLogic->load() > 0.5f;
    s.drift = drift->load() > 0.5f;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.smooth = smooth->load() > 0.5f;
    s.hostPulsesPerQuarter = hostStepChoices[juce::jlimit (0, 3, (int) hostSteps->load())];
    return s;
}

void SubharmoniconProcessor::readPanel()
{
    const auto settings = readSettings();
    engine.setSettings (settings);
    engine.setPlaying (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    pollPresses ([this] (int button) { engine.press (button == 0 ? Button::play : Button::next); });
}

void SubharmoniconProcessor::handleMidi (const juce::MidiMessage& message)
{
    if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        engine.allNotesOff();
        return;
    }
    if (message.isNoteOn())                engine.noteOn (message.getNoteNumber());
    else if (message.isNoteOff())          engine.noteOff (message.getNoteNumber());
    else if (message.isMidiClock())        engine.midiClockPulse();
    else if (message.isMidiStart())        engine.midiStart();
    else if (message.isMidiContinue())     engine.midiContinue();
    else if (message.isMidiStop())         engine.midiStop();
}

void SubharmoniconProcessor::endBlock()
{
    stepView.store ((1u << engine.currentStep (0)) | (1u << (4 + engine.currentStep (1))), std::memory_order_relaxed);
    playingView.store (engine.isPlaying(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
    midiClockView.store (engine.isMidiClockActive(), std::memory_order_relaxed);
}
} // namespace omega::subharmonicon
