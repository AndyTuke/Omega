#include "Plugin/BoomChickProcessor.h"

#include "Persistence/BoomChickState.h"
#include "Plugin/BoomChickBeats.h"
#include "Plugin/BoomChickFactoryPresets.h"
#include "UI/BoomChickEditor.h"

#include <Persistence/TrackPatternState.h>

namespace omega::boomchick
{
namespace
{
const juce::Identifier stateType { "OmegaBoomChick" };
constexpr int noteOfTrack[numTracks] = { 36, 38, 43, 48, 42, 46 };

// The drum a note plays, as on the original; -1: none.
int trackOf (int note)
{
    switch (note)
    {
        case 35: case 36:                   return kickTrack;
        case 38: case 40:                   return snareTrack;
        case 41: case 43: case 45: case 61: return drum1Track;
        case 47: case 48: case 50: case 60: return drum2Track;
        case 42: case 82:                   return closedTrack;
        case 44: case 46:                   return openTrack;
        default:                            return -1;
    }
}
} // namespace

juce::String muteId (int track) { return juce::String (trackIds[track]) + "Mute"; }

juce::AudioProcessorValueTreeState::ParameterLayout BoomChickProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    const juce::StringArray waveNames { "Triangle", "Saw", "Square", "Noise", "Triangle + Noise", "Saw + Noise", "Square + Noise" };
    addChoice (layout, "drum1Wave", "Drum 1 FM Wave", waveNames, 0);
    addChoice (layout, "drum2Wave", "Drum 2 FM Wave", waveNames, 0);
    juce::StringArray saves, songs { "Off" }, drums, pages { "1", "2", "3", "4" };
    for (int i = 1; i <= numSaves; ++i) saves.add (juce::String (i));
    for (int i = 1; i <= numSongs; ++i) songs.add (juce::String (i));
    for (const char* name : trackNames) drums.add (name);
    addChoice (layout, "sequence", "Sequence", saves, 0);
    addChoice (layout, "song", "Song", songs, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "dropOut", "Drop Out", false);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "roll", "Live Roll", false);
    addToggle (layout, "chance", "Live Chance", false);
    addToggle (layout, "live", "Live Mode", false);
    addChoice (layout, "track", "Selected Drum", drums, 0);
    addChoice (layout, "page", "Page", pages, 0);
    for (int t = 0; t < numTracks; ++t)
        addToggle (layout, muteId (t).toRawUTF8(), (juce::String (trackNames[t]) + " Mute").toRawUTF8(), false);
    addCableParameters (layout, BoomChickEngine::makePatchBay());
    return layout;
}

BoomChickProcessor::BoomChickProcessor() : SynthProcessor (product, stateType, createLayout(), juce::StringArray { "Kick", "Snare", "Drum 1", "Drum 2", "Hats" })
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (int t = 0; t < numTracks; ++t)
    {
        mutes[(size_t) t] = parameterPointer (muteId (t));
        stepViews[(size_t) t] = -1;
    }
    waves = { parameterPointer ("drum1Wave"), parameterPointer ("drum2Wave") };
    sequence = parameterPointer ("sequence");
    song = parameterPointer ("song");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    dropOut = parameterPointer ("dropOut");
    roll = parameterPointer ("roll");
    chance = parameterPointer ("chance");
    cacheCableParameters (engine.patchBay());
    playBeat ("Init", engine.memory(), engine.sequences());
    captureDefaultState();
}

juce::AudioProcessorEditor* BoomChickProcessor::createEditor() { return new BoomChickEditor (*this); }
const std::vector<omega::FactoryPreset>& BoomChickProcessor::presetTable() const { return factoryPresets(); }

void BoomChickProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    noteLength = (int) (0.01 * engineSampleRate);
    notes = {};
}

// ---- Audio thread

void BoomChickProcessor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < waves.size(); ++i)
        s.waves[i] = juce::jlimit (0, (int) numFmWaves - 1, juce::roundToInt (waves[i]->load()));
    s.song = juce::jlimit (0, numSongs, juce::roundToInt (song->load())) - 1;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.run = mayRun (run->load() > 0.5f, engine.sequencer().transport().isMidiClockActive());
    s.recording = record->load() > 0.5f;
    s.droppedOut = dropOut->load() > 0.5f;
    s.rollHeld = roll->load() > 0.5f;
    s.chanceHeld = chance->load() > 0.5f;
    for (int t = 0; t < numTracks; ++t)
        s.muted |= mutes[(size_t) t]->load() > 0.5f ? 1u << t : 0u;

    // Another save is chosen: taken when the longest track comes round. A preset or a project brings its own sequence with it.
    const int chosen = juce::jlimit (0, numSaves - 1, juce::roundToInt (sequence->load()));
    if (const auto loads = loadsFinished.load(); loads != loadsSeen || sequenceSeen < 0)
    {
        loadsSeen = loads;
        engine.sequencer().load (-1); // one chosen before it is not wanted any more
    }
    else if (chosen != sequenceSeen)
        engine.sequencer().load (chosen);
    sequenceSeen = chosen;

    engine.setSettings (s);
    applyCables (engine.patchBay());
    if (restartAsked.exchange (false))
        engine.sequencer().restart();
    if (dropInAsked.exchange (false))
        engine.sequencer().dropIn();
    if (const auto struck = drumKeys.exchange (0, std::memory_order_relaxed); struck != 0)
        for (int t = 0; t < numTracks; ++t)
            if ((struck >> t & 1u) != 0)
                engine.play (t);
}

// What it plays goes out as notes, each 10 ms long; what comes in at its sockets does not.
omega::StereoSample BoomChickProcessor::tickEngine() noexcept
{
    const float out = engine.tick();
    for (int t = 0; t < numTracks; ++t)
        if (auto& n = notes[(size_t) t]; n.left > 0 && --n.left == 0)
            sendNote (n.channel, noteOfTrack[t], false);
    if (const auto struck = engine.takeStruck(); struck != 0)
    {
        for (int t = 0; t < numTracks; ++t)
            if ((struck >> t & 1u) != 0)
            {
                auto& n = notes[(size_t) t];
                if (n.left > 0)
                    sendNote (n.channel, noteOfTrack[t], false);
                n = { noteLength, engine.memory().channels[t].load (std::memory_order_relaxed) };
                sendNote (n.channel, noteOfTrack[t], true);
            }
        struckView.fetch_or (struck, std::memory_order_relaxed);
    }
    return { out, out };
}

void BoomChickProcessor::handleMidi (const juce::MidiMessage& m)
{
    auto& transport = engine.sequencer().transport();
    if (m.isNoteOn())            return engine.play (trackOf (m.getNoteNumber())); // on any channel
    if (hostSync->load() < 0.5f) // it keeps its own time
        return;
    if (m.isMidiClock())    transport.midiClockPulse();
    else if (m.isMidiStart())    engine.sequencer().midiStart();
    else if (m.isMidiContinue()) transport.midiContinue();
    else if (m.isMidiStop())     transport.midiStop();
}

void BoomChickProcessor::endBlock()
{
    const auto& player = engine.sequencer();
    for (int t = 0; t < numTracks; ++t)
        stepViews[(size_t) t].store (player.playingStep (t), std::memory_order_relaxed);
    songPartView.store (player.playingSongPart(), std::memory_order_relaxed);
    droppedView.store (player.isDroppedOut(), std::memory_order_relaxed);
}

// ---- Message thread

void BoomChickProcessor::setSwitch (const char* id, bool on)
{
    if (auto* p = apvts.getParameter (id); p != nullptr && (p->getValue() > 0.5f) != on)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p->endChangeGesture();
    }
}

void BoomChickProcessor::playPressed()
{
    if (! runIsOn())
    {
        setSwitch ("dropOut", false);
        startSequencer();
    }
    else if (dropOut->load() > 0.5f)
        setSwitch ("dropOut", false); // back when the longest track comes round
    else if (isDroppedOut())
        dropInAsked = true; // pressed twice: now
    else
        restartAsked = true;
}

void BoomChickProcessor::stopPressed()
{
    if (runIsOn() && dropOut->load() < 0.5f && ! isDroppedOut())
        return setSwitch ("dropOut", true);
    stopSequencer();
    setSwitch ("dropOut", false);
}

void BoomChickProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeTrackPatterns (state, engine.sequences());
    writeMemory (state, engine.memory());
}

void BoomChickProcessor::readExtraState (const juce::ValueTree& state)
{
    readTrackPatterns (state, engine.sequences());
    readMemory (state, engine.memory());
}

void BoomChickProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playBeat (preset.name, engine.memory(), engine.sequences()); }
} // namespace omega::boomchick
