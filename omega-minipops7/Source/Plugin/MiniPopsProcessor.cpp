#include "Plugin/MiniPopsProcessor.h"
#include "Plugin/MiniPopsFactoryPresets.h"
#include "UI/MiniPopsEditor.h"

namespace omega::minipops7
{
namespace
{
const juce::Identifier stateType { "OmegaMiniPops7" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout MiniPopsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray names;
    for (const auto& i : instruments)
        names.add (i.name);
    addChoice (layout, "instrument", "Instrument", names, 0);
    addChoice (layout, "variant", "Drum Variant", { "1", "2" }, 0);
    addChoice (layout, "distortionOn", "Distortion Switch", { "Off", "On" }, 0);
    addChoice (layout, "mode", "Mode", { "Pattern Play", "Pattern Write", "Track Play", "Track Write" }, 1);
    addStepParameters (layout);
    addCableParameters (layout, MiniPopsEngine::makePatchBay());
    return layout;
}

MiniPopsProcessor::MiniPopsProcessor() : RhythmBoxProcessor (product, stateType, createLayout(),
                                                               juce::StringArray { "Bass Drum", "Snare", "Cymbal", "Low Bongo", "High Bongo", "Conga", "Claves", "Cowbell", "Hi-Hat", "Rimshot", "Quijada", "Tambourine", "Guiro" })
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    instrument = parameterPointer ("instrument");
    variant = parameterPointer ("variant");
    distortionOn = parameterPointer ("distortionOn");
    mode = parameterPointer ("mode");
    cacheStepParameters();
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* MiniPopsProcessor::createEditor() { return new MiniPopsEditor (*this); }

const std::vector<omega::FactoryPreset>& MiniPopsProcessor::presetTable() const { return factoryPresets(); }

void MiniPopsProcessor::readPanel()
{
    engine.sequencer().selectPattern (selectedPattern());
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.instrument = chosen();
    s.otherSnare = isOn (variant);
    s.distortionOn = isOn (distortionOn);
    s.writing = choiceIn (mode, 4) == 1;
    readSteps (s, engine.transport().isMidiClockActive());
    engine.setSettings (s);
    applyCables (engine.patchBay());
    pollPresses ([this] (int) { songMode() == SongMode::none ? engine.tap() : leapToSign(); });
}

void MiniPopsProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())  engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber());
    else sendClockTo (engine, m);
}

juce::String MiniPopsProcessor::rhythmName (const omega::DrumPattern& p) const
{
    for (const auto& r : rhythms)
        if (inSixteenths (r.pattern) == p)
            return r.name;
    return {};
}
} // namespace omega::minipops7
