#include "Plugin/DfamProcessor.h"
#include "Plugin/DfamFactoryPresets.h"
#include "UI/DfamEditor.h"

namespace omega::dfam
{
namespace
{
const juce::Identifier stateType { "OmegaDfam" };
constexpr int hostStepChoices[] = { 1, 2, 4, 8 };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout DfamProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    addChoice (layout, "vco1Wave", "VCO 1 Wave", { "Triangle", "Square" }, 0);
    addChoice (layout, "vco2Wave", "VCO 2 Wave", { "Triangle", "Square" }, 0);
    addToggle (layout, "hardSync", "Hard Sync", false);
    addChoice (layout, "vcfMode", "VCF Mode", { "Low Pass", "High Pass" }, 0);
    addChoice (layout, "vcaAttack", "VCA EG Attack", { "Fast", "Slow" }, 0);
    addChoice (layout, "seqPitchMod", "Seq Pitch Mod", { "VCO 1+2", "Off", "VCO 2" }, 0);
    addToggle (layout, "run", "Run / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addChoice (layout, "hostSteps", "Host Steps Per Quarter", { "1", "2", "4", "8" }, 2);
    addToggle (layout, "advance", "Advance (press)", false);
    addToggle (layout, "trigger", "Trigger (press)", false);

    addCableParameters (layout, DfamEngine::makePatchBay());
    return layout;
}

DfamProcessor::DfamProcessor() : SynthProcessor (stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));

    vco1Wave = parameterPointer ("vco1Wave");
    vco2Wave = parameterPointer ("vco2Wave");
    hardSync = parameterPointer ("hardSync");
    vcfMode = parameterPointer ("vcfMode");
    vcaAttack = parameterPointer ("vcaAttack");
    seqPitchMod = parameterPointer ("seqPitchMod");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    hostSteps = parameterPointer ("hostSteps");
    cacheButton ("advance");
    cacheButton ("trigger");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* DfamProcessor::createEditor()
{
    return new DfamEditor (*this);
}

const std::vector<omega::FactoryPreset>& DfamProcessor::presetTable() const
{
    return factoryPresets();
}

void DfamProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
}

Settings DfamProcessor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.vco1Square = vco1Wave->load() > 0.5f;
    s.vco2Square = vco2Wave->load() > 0.5f;
    s.hardSync = hardSync->load() > 0.5f;
    s.highPass = vcfMode->load() > 0.5f;
    s.slowVcaAttack = vcaAttack->load() > 0.5f;
    s.seqPitchMod = (SeqPitchMod) juce::jlimit (0, 2, (int) seqPitchMod->load());
    s.run = run->load() > 0.5f;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.hostPulsesPerQuarter = hostStepChoices[juce::jlimit (0, 3, (int) hostSteps->load())];
    return s;
}

void DfamProcessor::beginBlock (int)
{
    engine.setSettings (readSettings());
    applyCables (engine.patchBay());
    pollPresses ([this] (int button) { engine.press (button == 0 ? Button::advance : Button::trigger); });

    double ppq = 0.0, bpm = 120.0;
    bool playing = false;
    if (getHostTransport (ppq, bpm, playing))
        engine.setHostTransport (ppq, bpm, playing);
}

void DfamProcessor::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())                engine.noteOn (message.getNoteNumber());
    else if (message.isMidiClock())        engine.midiClockPulse();
    else if (message.isMidiStart())        engine.midiStart();
    else if (message.isMidiContinue())     engine.midiContinue();
    else if (message.isMidiStop())         engine.midiStop();
}

void DfamProcessor::endBlock()
{
    stepView.store (engine.currentStep(), std::memory_order_relaxed);
    runningView.store (engine.isRunning(), std::memory_order_relaxed);
    midiClockView.store (engine.isMidiClockActive(), std::memory_order_relaxed);
}
} // namespace omega::dfam

// The host's entry point for the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new omega::dfam::DfamProcessor();
}
