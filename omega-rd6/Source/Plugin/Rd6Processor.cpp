#include "Plugin/Rd6Processor.h"
#include "Plugin/Rd6FactoryPresets.h"
#include "UI/Rd6Editor.h"

namespace omega::rd6
{
namespace
{
const juce::Identifier stateType { "OmegaRd6" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Rd6Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray placeNames;
    for (int i = 0; i < numPlaces; ++i)
        placeNames.add (i == cymbalOrClap ? "Cymbal / Clap" : voiceName (places[(size_t) i]));
    addChoice (layout, "mode", "Mode", { "Pattern Play", "Pattern Write", "Track Play", "Track Write" }, 0);
    addChoice (layout, "instrument", "Instrument", placeNames, 1);
    addChoice (layout, "clap", "Select", { "Cymbal", "Clap" }, 0);
    addToggle (layout, "distortionOn", "Distortion On", false);
    addStepParameters (layout);

    addCableParameters (layout, Rd6Engine::makePatchBay());
    return layout;
}

Rd6Processor::Rd6Processor() : RhythmBoxProcessor (product, stateType, createLayout(), juce::StringArray { "Bass Drum", "Snare Drum", "Low Tom", "High Tom", "Cymbal", "Clap", "Open Hi-Hat", "Closed Hi-Hat" })
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    mode = parameterPointer ("mode");
    instrument = parameterPointer ("instrument");
    clapOnKeys = parameterPointer ("clap");
    distortionOn = parameterPointer ("distortionOn");
    cacheStepParameters();
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* Rd6Processor::createEditor() { return new Rd6Editor (*this); }

const std::vector<omega::FactoryPreset>& Rd6Processor::presetTable() const { return factoryPresets(); }

juce::String Rd6Processor::rhythmName (const omega::DrumPattern& p) const
{
    for (int i = 0; i < (int) beats.size(); ++i)
        if (startingPattern (i) == p)
            return beats[(size_t) i].name;
    return {};
}

int Rd6Processor::chosen() const noexcept
{
    const int place = choiceIn (instrument, numPlaces);
    return place == cymbalOrClap && isOn (clapOnKeys) ? (int) clap : places[(size_t) place];
}

void Rd6Processor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.writing = choiceIn (mode, 4) == 1;
    s.pattern = selectedPattern();
    s.voice = chosen();
    s.distortionOn = isOn (distortionOn);
    readSteps (s, engine.transport().isMidiClockActive());
    engine.setSettings (s);
    applyCables (engine.patchBay());
    pollPresses ([this] (int) { songMode() == SongMode::none ? engine.tap() : leapToSign(); });
}

void Rd6Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); // every voice dies away by itself, so note-offs mean nothing
    else
        sendClockTo (engine, m);
}
} // namespace omega::rd6
