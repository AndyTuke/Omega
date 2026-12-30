#include "Plugin/VolcaNubassProcessor.h"

#include "Plugin/VolcaNubassFactoryPresets.h"
#include "Plugin/VolcaNubassLines.h"
#include "UI/VolcaNubassEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcanubass
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaNubass" };
const juce::StringArray& laneNames()
{
    static const juce::StringArray names { "pitch", "saturation", "level", "cutoff", "peak", "attack", "decay", "egInt", "accent", "lfoRate", "lfoInt",
                                           "saturationEnd", "levelEnd", "cutoffEnd", "peakEnd", "attackEnd", "decayEnd", "egIntEnd", "accentEnd", "lfoRateEnd", "lfoIntEnd" };
    return names;
}

juce::String pitchText (float v, int) { const float t = semitonesOf (v); return (t > 0.005f ? "+" : "") + juce::String (t, 2) + " st"; }
float pitchValue (const juce::String& t) { return juce::jlimit (0.0f, 1.0f, (t.getFloatValue() + 12.0f) / 24.0f); }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaNubassProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { knobSpecs[pitch].id, 1 }, knobSpecs[pitch].name, juce::NormalisableRange<float> (0.0f, 1.0f), knobSpecs[pitch].defaultValue,
                                                             juce::AudioParameterFloatAttributes().withStringFromValueFunction (pitchText).withValueFromStringFunction (pitchValue)));
    addKnobParameters (layout, knobSpecs + saturation, numKnobs - saturation);
    addSequenceParameters (layout, numSequences);
    addChainParameter (layout, numSequences);
    addChoice (layout, "wave", "VTO Wave", { "Saw", "Square" }, 0);
    addChoice (layout, "lfoWave", "LFO Wave", { "Triangle", "Square" }, 0);
    addToggle (layout, "lfoAmp", "LFO To Amp", false);
    addToggle (layout, "lfoPitch", "LFO To Pitch", false);
    addToggle (layout, "lfoCutoff", "LFO To Cutoff", true);
    addToggle (layout, "lfoSync", "LFO Sync", false);
    addToggle (layout, "sustain", "Sustain", false);
    addToggle (layout, "recordKnobs", "Motion Record", true);
    addCableParameters (layout, VolcaNubassEngine::makePatchBay());
    return layout;
}

VolcaNubassProcessor::VolcaNubassProcessor() : MotionProcessor (product, stateType, createLayout())
{
    attach (engine.motionSequencer());
    std::vector<MotionKnob> turned;
    for (int i = 0; i < numKnobs; ++i)
    {
        knobParameters[(size_t) i] = parameterPointer (knobSpecs[i].id);
        if (i < numMotionKnobs)
            turned.push_back ({ knobSpecs[i].id, 0, i });
    }
    cacheMotionKnobs (turned);
    wave = parameterPointer ("wave");
    lfoWave = parameterPointer ("lfoWave");
    lfoAmp = parameterPointer ("lfoAmp");
    lfoPitch = parameterPointer ("lfoPitch");
    lfoCutoff = parameterPointer ("lfoCutoff");
    lfoSync = parameterPointer ("lfoSync");
    sustain = parameterPointer ("sustain");
    motionOn = parameterPointer ("recordKnobs");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaNubassProcessor::createEditor() { return new VolcaNubassEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaNubassProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaNubassProcessor::readPanel()
{
    const auto isOn = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.steps.recordedKnobs = isOn (motionOn) ? ~0u : 0u;
    s.square = isOn (wave);
    s.lfoSquare = isOn (lfoWave);
    s.lfoToAmp = isOn (lfoAmp);
    s.lfoToPitch = isOn (lfoPitch);
    s.lfoToCutoff = isOn (lfoCutoff);
    s.lfoSync = isOn (lfoSync);
    s.sustain = isOn (sustain);
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

void VolcaNubassProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaNubassProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t low = 0, high = 0;
    if (const int note = engine.noteSounding(); note >= 0)
        (note < 64 ? low : high) |= std::uint64_t { 1 } << note % 64;
    glowView.store (std::max (0.8f * glow(), std::min (1.0f, engine.takeGlow())), std::memory_order_relaxed);
    showSounding (low, high);
}

// ---- States and presets

void VolcaNubassProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numRows);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());
}

void VolcaNubassProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numRows);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());
}

void VolcaNubassProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playLines (preset.name, sequencer(), notes(), motion()); }
} // namespace omega::volcanubass
