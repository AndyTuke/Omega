// Unit tests for the OXI ONE MKII driven as a host drives it: the notes it sends, above all. Run by CTest.

#include "Persistence/OxiOneMidiFile.h"
#include "Plugin/OxiOneFactoryPresets.h"
#include "Plugin/OxiOneProcessor.h"
#include "UI/OxiOneSurface.h"

#include <UI/LitKey.h>
#include <UI/PadGrid.h>
#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace
{
int failures = 0;

using namespace omega::oxione;
namespace when = omega::when;
constexpr double rate = 48000.0;
constexpr int block = 480; // a hundredth of a second

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (playing);
        return p;
    }
};

struct Sent { int at, channel, note; bool on; };

struct Rig
{
    OxiOneProcessor p;
    Host host;
    std::vector<Sent> sent;
    std::vector<juce::MidiMessage> toSend; // with the next block
    int now = 0;
    float loudest = 0.0f;

    explicit Rig (bool withHost = true)
    {
        if (withHost)
            p.setPlayHead (&host);
        p.prepareToPlay (rate, block);
    }
    ~Rig() { p.setPlayHead (nullptr); }
    void set (const juce::String& id, float value)
    {
        auto* parameter = p.getState().getParameter (id);
        CHECK (parameter != nullptr);
        if (parameter != nullptr)
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    }
    void run (int blocks, bool bypassed = false)
    {
        for (; blocks > 0; --blocks)
        {
            juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
            juce::MidiBuffer midi;
            for (const auto& m : std::exchange (toSend, {}))
                midi.addEvent (m, 0);
            bypassed ? p.processBlockBypassed (b, midi) : p.processBlock (b, midi);
            for (const auto m : midi)
                sent.push_back ({ now + m.samplePosition, m.getMessage().getChannel(), m.getMessage().getNoteNumber(), m.getMessage().isNoteOn() });
            loudest = std::max (loudest, b.getMagnitude (0, block));
            now += block;
            if (host.playing)
                host.ppq += 0.02;
        }
    }
    int hanging() const
    {
        int n = 0;
        for (const auto& s : sent)
            n += s.on ? 1 : -1;
        return n;
    }
};

// A pattern of this device's own making, in the first sequencer: a note on every fourth step.
void writeFour (OxiOneProcessor& p, int note = 60)
{
    for (int i = 0; i < 16; i += 4)
        p.project().playing.edited (0).steps[0][(size_t) i].notes = Notes::only (note);
}

// Eight steps a second at 120, each note at its own sample; nothing left on when the song stops, or under a bypass.
void sendsItsNotesInTime()
{
    Rig r;
    writeFour (r.p);
    r.run (200);
    std::vector<Sent> on, off;
    for (const auto& s : r.sent)
        (s.on ? on : off).push_back (s);
    CHECK (on.size() == 4 && off.size() == 4 && r.loudest == 0.0f);
    for (size_t i = 0; i < on.size() && i < off.size(); ++i)
        CHECK (std::abs (on[i].at - (int) i * 24000) <= 4 && std::abs (off[i].at - on[i].at - 3000) <= 60 && on[i].note == 60 && on[i].channel == 1);
    r.host.ppq = 0.0;
    r.run (4);
    CHECK (r.hanging() == 1 && r.p.isRunning() && r.p.playingStep (0, 0) == 0 && r.p.playingStep (0, 5) == -1);
    r.run (4, true);
    CHECK (r.hanging() == 0);
    r.host.ppq = 0.0;
    r.run (4);
    r.host.playing = false;
    r.run (4);
    CHECK (r.hanging() == 0);
    CHECK (! r.p.isRunning());
    CHECK (r.p.playingStep (0, 0) == -1);
}

void obeysItsParameters()
{
    Rig r;
    writeFour (r.p);
    r.set (ids::transposes[0], 12.0f);
    r.run (30);
    CHECK (! r.sent.empty() && r.sent.front().note == 72);
    r.set (ids::mutes[0], 1.0f);
    r.run (5);
    r.sent.clear();
    r.run (100);
    CHECK (r.sent.empty());
}

// Without a song its own PLAY starts it, at its own tempo; by MIDI, START and the clock do.
void playsWithoutASong()
{
    Rig r (false);
    r.p.setCanSyncToHost (false);
    writeFour (r.p);
    r.set ("tempo", 240.0f);
    r.run (5);
    if (! r.p.runIsOn())
        r.p.toggleRun();
    r.run (110);
    int notes = 0;
    for (const auto& s : r.sent)
        notes += s.on;
    CHECK (r.p.isRunning() && notes >= 4 && notes <= 6);
    r.p.stopSequencer();
    r.run (4);
    CHECK (! r.p.isRunning() && r.hanging() == 0);

    Rig m (false);
    m.p.setCanSyncToHost (false);
    writeFour (m.p);
    m.set (ids::syncSource, 2.0f);
    m.p.startSequencer();
    m.run (5);
    m.sent.clear();
    m.toSend.push_back (juce::MidiMessage::midiStart());
    for (int i = 0; i < 96; ++i) // four beats of 24
    {
        m.toSend.push_back (juce::MidiMessage::midiClock());
        m.run (2);
    }
    notes = 0;
    for (const auto& s : m.sent)
        notes += s.on;
    CHECK (notes == 4);
}

// Keys that come in play the sequencer that is shown, on its channel, and are written down while it records.
void playsAndRecordsKeys()
{
    Rig r;
    r.p.project().selected = 3;
    r.p.project().recording = 1;
    r.run (24); // 0.48 of a beat: about step 3
    r.toSend.push_back (juce::MidiMessage::noteOn (1, 65, (juce::uint8) 90));
    r.run (3);
    r.toSend.push_back (juce::MidiMessage::noteOff (1, 65));
    r.run (3);
    CHECK (r.sent.size() == 2 && r.sent[0].channel == 4 && r.sent[0].note == 65 && r.hanging() == 0);
    int written = 0;
    for (const auto& s : r.p.project().playing.edited (3).steps[0])
        written += Notes::has (s.notes, 65);
    CHECK (written == 1);
}

void isSavedAndLoaded()
{
    Rig r;
    auto& project = r.p.project();
    writeFour (r.p, 64);
    auto& p = project.playing.edited (0);
    p.scale = 3;
    p.tracks[0].direction = (std::uint8_t) Direction::pong;
    p.tracks[0].end = 100;
    p.steps[0][4].changeSound ([] (Sound& s) { s.velocity = 33; s.trig = when::flow; s.offset = -12; });
    p.steps[0][8].changeClimb ([] (Climb& c) { c.amount = -3; c.mode = Climb::pendulum; });
    auto drums = std::make_unique<Pattern>();
    drums->mode = (std::uint8_t) Mode::multitrack;
    drums->steps[7][127].notes = Notes::only (41);
    drums->tracks[7].muted = 1;
    project.saved[6][15] = std::move (drums);
    project.cvs[2].sequencer = 7;
    project.gates[5].threshold = 17;
    project.nudge[1] = -40;
    project.slot[4] = 9;
    {
        auto matrix = std::make_unique<Pattern>();
        matrix->mode = (std::uint8_t) Mode::matriceal;
        matrix->matrix[3].lanes[Lane::interval].steps[15].value = -5;
        matrix->matrix[3].lanes[Lane::interval].steps[15].chance = 33;
        matrix->matrix[1].restart = 12;
        project.saved[1][0] = std::move (matrix);
        auto tune = std::make_unique<Pattern>();
        tune->mode = (std::uint8_t) Mode::stochastic;
        tune->tune.notes[11] = 8;
        tune->tune.octaves = 3;
        tune->keyArp.turned = -7;
        project.saved[1][1] = std::move (tune);
        project.latch = 1;
        auto domino = std::make_unique<Pattern>();
        domino->mode = (std::uint8_t) Mode::domino;
        domino->steps[1][31].notes = Notes::only (99);
        domino->tracks[1].end = 31;
        project.saved[2][0] = std::move (domino);
        auto saga = std::make_unique<Pattern>();
        saga->mode = (std::uint8_t) Mode::saga;
        saga->steps[0][63].changeSound ([] (Sound& s) { s.duration = 11; }); // a rest
        saga->tracks[0].end = 63;
        project.saved[2][1] = std::move (saga);

        // A MIDI file of two tracks, longer than is kept, with something in it that is no note.
        juce::MidiFile file;
        file.setTicksPerQuarterNote (480);
        juce::MidiMessageSequence one, two;
        one.addEvent (juce::MidiMessage::tempoMetaEvent (400000), 0.0);
        one.addEvent (juce::MidiMessage::controllerEvent (1, 7, 100), 0.0);
        one.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90), 480.0);
        one.addEvent (juce::MidiMessage::noteOff (1, 60), 960.0);
        two.addEvent (juce::MidiMessage::noteOn (2, 72, (juce::uint8) 50), 6 * 480.0 + 9.0);
        two.addEvent (juce::MidiMessage::noteOff (2, 72), 6 * 480.0 + 250.0);
        two.addEvent (juce::MidiMessage::noteOn (2, 73, (juce::uint8) 50), 40 * 480.0);
        two.addEvent (juce::MidiMessage::noteOff (2, 73), 41 * 480.0);
        file.addTrack (one);
        file.addTrack (two);
        const juce::TemporaryFile place (".mid");
        {
            juce::FileOutputStream out (place.getFile());
            CHECK (file.writeTo (out));
        }
        const auto clip = readMidiFile (place.getFile());
        CHECK (clip != nullptr && clip->notes.size() == 2 && clip->bars == 2);
        if (clip != nullptr && clip->notes.size() == 2)
            CHECK (clip->notes[0].at == 24 && clip->notes[0].length == 24 && clip->notes[0].velocity == 90 && clip->notes[1].at == 144 && clip->notes[1].length == 12);
        auto player = std::make_unique<Pattern>();
        player->mode = (std::uint8_t) Mode::player;
        player->clip = clip;
        project.saved[2][2] = std::move (player);

        // What is no MIDI file, or is a broken one, gives nothing and does no harm.
        CHECK (readMidiFile (juce::File::getCurrentWorkingDirectory().getChildFile ("there is none.mid")) == nullptr);
        juce::MemoryBlock bytes;
        CHECK (place.getFile().loadFileAsData (bytes));
        juce::Random luck (9);
        for (int i = 0; i < 200; ++i)
        {
            auto broken = bytes;
            for (int n = 0; n < 4; ++n)
                broken[(size_t) luck.nextInt ((int) broken.getSize())] = (char) luck.nextInt (256);
            CHECK (place.getFile().replaceWithData (broken.getData(), (size_t) (1 + luck.nextInt ((int) broken.getSize()))));
            if (const auto read = readMidiFile (place.getFile()))
                CHECK (! read->notes.empty() && read->bars >= 1 && read->bars <= 8 && read->notes.back().at < 768);
        }
    }
    project.songs[2].lanes[6][63] = { 16, 0, SongSlot::other, 77, 3 };
    project.songs[2].master = 7;
    project.songOn = 2;
    project.songIsArmed = true;
    project.groove = 9;
    project.grooveTime = -55;
    juce::MemoryBlock saved;
    r.p.getStateInformation (saved);

    Rig other;
    writeFour (other.p, 50);
    other.p.setStateInformation (saved.getData(), (int) saved.getSize());
    other.run (2);
    auto& q = other.p.project();
    const auto& copy = q.playing.edited (0);
    CHECK (Notes::at (copy.steps[0][4].notes, 0) == 64 && copy.scale == 3 && copy.tracks[0].direction == (int) Direction::pong && copy.tracks[0].end == 100);
    CHECK (copy.steps[0][4].sound.get() == p.steps[0][4].sound.get() && copy.steps[0][8].climb.get() == p.steps[0][8].climb.get());
    CHECK (q.latch == 1 && q.saved[1][0] != nullptr && q.saved[1][1] != nullptr);
    if (q.saved[1][0] != nullptr && q.saved[1][1] != nullptr)
    {
        const auto& last = q.saved[1][0]->matrix[3].lanes[Lane::interval].steps[15];
        CHECK (last.value == -5 && last.chance == 33 && q.saved[1][0]->matrix[1].restart == 12 && q.saved[1][0]->matrix[0].lanes[Lane::velocity].steps[7].value == 75);
        CHECK (q.saved[1][1]->tune.notes[11] == 8 && q.saved[1][1]->tune.notes[10] == 4 && q.saved[1][1]->tune.octaves == 3 && q.saved[1][1]->keyArp.turned == -7);
    }
    CHECK (q.songs[2].lanes[6][63] == project.songs[2].lanes[6][63] && q.songs[2].master == 7 && q.songs[0].isEmpty() && q.songOn == 2 && q.songIsArmed);
    CHECK (q.groove == 9 && q.grooveTime == -55 && q.grooveLength == 16);
    CHECK (q.saved[2][0] != nullptr && q.saved[2][1] != nullptr && q.saved[2][2] != nullptr);
    if (q.saved[2][0] != nullptr && q.saved[2][1] != nullptr && q.saved[2][2] != nullptr)
    {
        CHECK (Notes::at (q.saved[2][0]->steps[1][31].notes, 0) == 99 && q.saved[2][0]->tracks[1].end == 31);
        CHECK (q.saved[2][1]->steps[0][63].getSound().duration == 11 && q.saved[2][1]->tracks[0].end == 63);
        const auto& clip = q.saved[2][2]->clip;
        CHECK (clip != nullptr && clip->notes.size() == 2 && clip->bars == 2 && clip->notes[1].at == 144 && clip->notes[1].note == 72 && ! clip->name.empty());
    }
    CHECK (q.saved[6][15] != nullptr && q.saved[6][14] == nullptr);
    if (q.saved[6][15] != nullptr)
        CHECK (Notes::at (q.saved[6][15]->steps[7][127].notes, 0) == 41 && q.saved[6][15]->tracks[7].muted == 1);
    CHECK (q.cvs[2].sequencer == 7 && q.gates[5].threshold == 17 && q.nudge[1] == -40 && q.slot[4] == 9);

    // Damaged: whatever its numbers are, it loads within range or not at all.
    juce::Random random (3);
    for (int i = 0; i < 60; ++i)
    {
        auto broken = saved;
        for (int n = 0; n < 6; ++n)
            broken[(size_t) (40 + random.nextInt ((int) broken.getSize() - 60))] = (char) ('0' + random.nextInt (10));
        other.p.setStateInformation (broken.getData(), (int) broken.getSize());
        other.run (2);
    }
    CHECK (other.p.project().playing.edited (0).tracks[0].length() >= 1);
}

void everyPresetPlays()
{
    Rig r;
    r.p.project().saved[0][0] = std::make_unique<Pattern>();
    r.p.project().saved[0][5] = std::make_unique<Pattern>();
    for (int i = 0; i < (int) gridPresets().size() - 1; ++i) // the last one is empty
    {
        r.p.getPresets().loadFactory (i);
        r.sent.clear();
        r.run (250);
        int notes = 0;
        for (const auto& s : r.sent)
            notes += s.on;
        std::printf ("%s: %d notes in 2.5 s\n", gridPresets()[(size_t) i].name, notes);
        CHECK (notes >= 6);
    }
    CHECK (r.p.project().saved[0][0] != nullptr && r.p.project().saved[0][5] != nullptr && r.p.project().slot[0] == 1); // yours stay, and SAVE spares them
    r.p.getPresets().loadFactory ((int) gridPresets().size() - 1);
    r.run (5);
    r.sent.clear();
    r.run (100);
    CHECK (r.sent.empty() && r.hanging() == 0);
}

// The window's pads, keys and knobs reach the sequencer; the rest of what they do is in SurfaceTests.
void theWindowWorks()
{
    Rig r;
    r.host.playing = false;
    std::unique_ptr<juce::AudioProcessorEditor> window (r.p.createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor == nullptr)
        return;
    std::vector<omega::ui::LitKey*> keys;
    std::vector<omega::ui::TurningKnob*> knobs;
    omega::ui::PadGrid* grid = nullptr;
    const std::function<void (juce::Component&)> find = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (auto* k = dynamic_cast<omega::ui::LitKey*> (child)) keys.push_back (k);
            if (auto* k = dynamic_cast<omega::ui::TurningKnob*> (child)) knobs.push_back (k);
            if (auto* g = dynamic_cast<omega::ui::PadGrid*> (child)) grid = g;
            find (*child);
        }
    };
    find (*editor);
    CHECK (keys.size() == (size_t) numKeys && knobs.size() == 4 && grid != nullptr);
    if (keys.size() != (size_t) numKeys || knobs.size() != 4 || grid == nullptr)
        return;
    const auto press = [&] (Key k) { keys[(size_t) k]->onDown (false); keys[(size_t) k]->onUp(); };
    const auto value = [&r] (const char* id) { return (int) std::lround (r.p.getState().getRawParameterValue (id)->load()); };

    grid->onDown (2, 7, false);
    grid->onUp();
    CHECK (r.p.project().playing.edited (0).steps[0][2].isOn());
    press (keyMute);
    press ((Key) (keySeq1 + 1));
    press (keyMute);
    CHECK (value (ids::mutes[1]) == 1);
    press (keyShift);
    knobs[0]->onTurn (7);
    CHECK (value ("tempo") == 127);
    press (keyShift);
    press (keyPerf);
    knobs[2]->onTurn (-5);
    CHECK (value (ids::transposes[2]) == -5);
    press (keyBack);
    r.host.playing = true;
    r.host.ppq = 0.0;
    r.run (40);
    CHECK (r.p.isRunning() && ! r.sent.empty());
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    sendsItsNotesInTime();
    obeysItsParameters();
    playsWithoutASong();
    playsAndRecordsKeys();
    isSavedAndLoaded();
    everyPresetPlays();
    theWindowWorks();
    std::printf (failures == 0 ? "All OXI ONE MKII processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
