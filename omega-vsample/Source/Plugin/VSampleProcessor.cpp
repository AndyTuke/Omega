#include "Plugin/VSampleProcessor.h"

#include "Audio/VSampleRecordings.h"
#include "Persistence/VSampleState.h"
#include "Plugin/VSampleBeats.h"
#include "Plugin/VSampleFactoryPresets.h"
#include "UI/VSampleEditor.h"

#include <Persistence/DrumPatternState.h>

namespace omega::vsample
{
namespace
{
const juce::Identifier stateType { "OmegaVSample" }, shownProperty { "shownSequence" };
constexpr std::size_t mostOwnSound = 4u << 20; // as much as the original's memory
constexpr int firstPadNote = 36;

juce::String numbered (int number, const char* name) { return (number < 10 ? "0" : "") + juce::String (number) + " " + name; }
juce::String speedText (float semitones) { return (semitones > 0.0f ? "+" : "") + juce::String (semitones, 1) + " st"; }
} // namespace

juce::String partId (int part, const char* what) { return "p" + juce::String (part + 1) + what; }

juce::AudioProcessorValueTreeState::ParameterLayout VSampleProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    juce::StringArray sequences, songs { "Off" }, parts, samples;
    for (int i = 1; i <= numSequences; ++i) sequences.add (juce::String (i));
    for (int i = 1; i <= numSongs; ++i)     songs.add (juce::String (i));
    for (int i = 1; i <= numParts; ++i)     parts.add (juce::String (i));
    for (int i = 0; i < numPlaces; ++i)     samples.add (numbered (i + 1, recordingName (i)));
    addChoice (layout, "sequence", "Sequence", sequences, 0);
    addChoice (layout, "song", "Song", songs, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "stepMode", "Step Mode", true);
    addChoice (layout, "part", "Selected Part", parts, 0);
    addChoice (layout, "syncRate", "Sync Pulse Every", { "Step", "2 Steps" }, 1);

    for (int p = 0; p < numParts; ++p)
    {
        const auto name = "Part " + juce::String (p + 1) + " ";
        addChoice (layout, partId (p, "Sample").toRawUTF8(), (name + "Sample").toRawUTF8(), samples, PartSound::initial (p).sample);
        for (int k = 0; k < numPartKnobs; ++k)
        {
            const auto& spec = partKnobs[k];
            const auto text = [k] (float v, int) { return k == speed ? speedText (v) : k == ampDecay && v >= neverFalls ? juce::String ("Off") : juce::String (juce::roundToInt (100.0f * v)) + "%"; };
            const auto value = [k] (const juce::String& t) { return k == speed ? t.getFloatValue() : t.trim().equalsIgnoreCase ("off") ? 1.0f : t.getFloatValue() / 100.0f; };
            layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { partId (p, spec.id), 1 }, name + spec.name, juce::NormalisableRange<float> (spec.min, spec.max), spec.initially,
                                                                     juce::AudioParameterFloatAttributes().withStringFromValueFunction (text).withValueFromStringFunction (value)));
        }
        for (const auto& s : partSwitches)
            addToggle (layout, partId (p, s.id).toRawUTF8(), (name + s.name).toRawUTF8(), s.initially);
        addToggle (layout, partId (p, "Mute").toRawUTF8(), (name + "Mute").toRawUTF8(), false);
    }
    addCableParameters (layout, VSampleEngine::makePatchBay());
    return layout;
}

VSampleProcessor::VSampleProcessor()
    : SynthProcessor (product, stateType, createLayout()), bank (numPlaces, machineRate, mostOwnSound, [] (int place) { return recording (place); })
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (int p = 0; p < numParts; ++p)
    {
        for (int v = 0; v < numPartValues; ++v)
        {
            const auto id = partId (p, v == 0 ? "Sample" : v <= numPartKnobs ? partKnobs[v - 1].id : partSwitches[v - 1 - numPartKnobs].id);
            partValues[(size_t) (p * numPartValues + v)] = parameterPointer (id);
            partParameters[(size_t) (p * numPartValues + v)] = apvts.getParameter (id);
        }
        mutes[(size_t) p] = parameterPointer (partId (p, "Mute"));
    }
    sequence = parameterPointer ("sequence");
    song = parameterPointer ("song");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    syncRate = parameterPointer ("syncRate");
    cacheCableParameters (engine.patchBay());
    playBeat ("Init", engine.memory(), engine.sequencer());
    captureDefaultState();
    isMade = true;
    startTimerHz (30);
}

VSampleProcessor::~VSampleProcessor() { stopTimer(); }

juce::AudioProcessorEditor* VSampleProcessor::createEditor() { return new VSampleEditor (*this); }
const std::vector<omega::FactoryPreset>& VSampleProcessor::presetTable() const { return factoryPresets(); }

void VSampleProcessor::prepareEngine (double engineSampleRate)
{
    makeSamplesReady();
    engine.prepare (engineSampleRate);
    sequenceSeen = -1;
}

// ---- The parameters and the memory

void VSampleProcessor::write (int s, int part, int which, float value) noexcept
{
    auto& m = engine.memory();
    if (which == 0)                 m.setSample (s, part, juce::roundToInt (value));
    else if (which <= numPartKnobs) m.setKnob (s, part, which - 1, value);
    else                            m.setSwitch (s, part, which - 1 - numPartKnobs, value > 0.5f);
}

float VSampleProcessor::inMemory (int s, int part, int which) const noexcept
{
    const auto& m = engine.memory();
    return which == 0 ? (float) m.sample (s, part) : which <= numPartKnobs ? m.knob (s, part, which - 1) : m.isOn (s, part, which - 1 - numPartKnobs) ? 1.0f : 0.0f;
}

void VSampleProcessor::takeIntoMemory (int s)
{
    for (int p = 0; p < numParts; ++p)
        for (int v = 0; v < numPartValues; ++v)
            write (s, p, v, partValues[(size_t) (p * numPartValues + v)]->load());
}

void VSampleProcessor::showSequence (int s)
{
    shown = -1;
    for (int p = 0; p < numParts; ++p)
        for (int v = 0; v < numPartValues; ++v)
        {
            auto* parameter = partParameters[(size_t) (p * numPartValues + v)];
            if (const float share = parameter->convertTo0to1 (inMemory (s, p, v)); std::abs (share - parameter->getValue()) > 1.0e-6f)
                parameter->setValueNotifyingHost (share);
        }
    shown = s;
}

// Message thread: what can wait for it.
void VSampleProcessor::timerCallback()
{
    bank.tidy();
    makeSamplesReady();
    if (loadsUnderWay.load() == 0 && songPartView.load() < 0) // a song's sequences go by too fast to show, and cannot be changed
        if (const int now = sequenceView.load(); now != shown.load())
            showSequence (now);
}

// The machine's own sounds are made the first time a sequence needs one.
void VSampleProcessor::makeSamplesReady()
{
    for (int s = 0; s < numSequences; ++s)
    {
        const auto steps = engine.sequencer().pattern (s);
        for (int p = 0; p < numParts; ++p)
            if (steps.hits[(size_t) p] != 0 || s == sequenceView.load())
                if (const auto place = engine.memory().sample (s, p); ! samplesAsked[(size_t) place].exchange (true))
                    bank.ensure (place);
    }
}

// ---- Audio thread

void VSampleProcessor::readPanel()
{
    if (isNonRealtime())
        makeSamplesReady(); // a song being written to a file has time, and does not wait for the timer
    bank.takeNew ([this] (int place, SampleBank::View data) noexcept { engine.setSample (place, data); });

    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jlimit (0, numSequences - 1, juce::roundToInt (sequence->load()));
    s.song = juce::jlimit (0, numSongs, juce::roundToInt (song->load())) - 1;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.run = mayRun (run->load() > 0.5f, engine.transport().isMidiClockActive());
    s.recording = record->load() > 0.5f;
    s.syncEverySecondStep = syncRate->load() > 0.5f;
    for (int p = 0; p < numParts; ++p)
        s.muted |= mutes[(size_t) p]->load() > 0.5f ? 1u << p : 0u;

    // The parts' knobs count only if they stood for one sequence from the first to the last of them.
    const int before = shown.load();
    PanelValues values;
    for (size_t i = 0; i < values.size(); ++i)
        values[i] = partValues[i]->load();
    const int now = shown.load() == before ? before : -1;
    if (const auto loads = loadsFinished.load(); loads != loadsSeen)
    {
        loadsSeen = loads;
        sequenceSeen = -1;
    }
    if (now >= 0 && now == sequenceSeen)
        for (int p = 0; p < numParts; ++p)
            for (int v = 0; v < numPartValues; ++v)
                if (const auto i = (size_t) (p * numPartValues + v); values[i] != valuesSeen[i])
                {
                    if (v >= 1 && v <= numPartKnobs && now == engine.currentSequence())
                        engine.turn (p, v - 1, values[i]);
                    else
                        write (now, p, v, values[i]);
                }
    sequenceSeen = now;
    valuesSeen = values;

    engine.setSettings (s);
    applyCables (engine.patchBay());
    if (const auto struck = pads.exchange (0, std::memory_order_relaxed); struck != 0)
        for (int p = 0; p < numParts; ++p)
            if ((struck >> p & 1u) != 0)
                engine.play (p);
}

// The keys from C2 up play the ten parts on any channel; as on the original, any other key plays its channel's part.
void VSampleProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int key = m.getNoteNumber() - firstPadNote;
        engine.play (juce::isPositiveAndBelow (key, numParts) ? key : m.getChannel() > 1 ? m.getChannel() - 1 : -1);
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.stopLoops();
    else if (m.isMidiClock())    engine.transport().midiClockPulse();
    else if (m.isMidiStart())    engine.midiStart();
    else if (m.isMidiContinue()) engine.transport().midiContinue();
    else if (m.isMidiStop())     engine.transport().midiStop();
}

void VSampleProcessor::endBlock()
{
    stepView.store (engine.playingStep(), std::memory_order_relaxed);
    sequenceView.store (engine.currentSequence(), std::memory_order_relaxed);
    songPartView.store (engine.sequencer().hasSong() ? std::max (0, engine.sequencer().playingSongPart()) : -1, std::memory_order_relaxed);
    std::uint32_t sounding = 0;
    for (int p = 0; p < numParts; ++p)
        sounding |= engine.isSounding (p) ? 1u << p : 0u;
    soundingView.store (sounding, std::memory_order_relaxed);
}

// ---- Samples, states and presets

juce::String VSampleProcessor::sampleName (int place) const
{
    const auto own = bank.nameOf (place);
    return own.isNotEmpty() ? own : juce::String (recordingName (place));
}

juce::Result VSampleProcessor::loadSample (int place, const juce::File& file)
{
    const auto result = bank.load (place, file);
    if (result.wasOk())
        edited();
    return result;
}

void VSampleProcessor::clearSample (int place)
{
    bank.clear (place);
    edited();
}

void VSampleProcessor::writeExtraState (juce::ValueTree& state) const
{
    const int onPanel = shown.load();
    state.setProperty (shownProperty, onPanel, nullptr);
    writeDrumPatterns (state, engine.sequencer(), numParts);
    writeSounds (state, engine.memory(), onPanel);
    if (isMade) // the state it starts in says nothing of samples, so that Init and its presets leave the player's own alone
        bank.write (state);
}

void VSampleProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, engine.sequencer(), numParts);
    readSounds (state, engine.memory());
    bank.read (state);
    const int s = juce::jlimit (-1, numSequences - 1, (int) state.getProperty (shownProperty, 0));
    if (s >= 0) // its knobs are the parameters, which have been read already
        takeIntoMemory (s);
    shown = s;
    sequenceView = s >= 0 ? s : juce::jlimit (0, numSequences - 1, juce::roundToInt (sequence->load()));
    makeSamplesReady();
}

void VSampleProcessor::applyPresetExtras (const omega::FactoryPreset& preset)
{
    playBeat (preset.name, engine.memory(), engine.sequencer());
    showSequence (0);
    makeSamplesReady();
}
} // namespace omega::vsample
