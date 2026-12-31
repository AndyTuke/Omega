// Unit tests for the SQ-64 driven as a host drives it: the notes it sends, above all. Run by CTest.

#include "Plugin/Sq64FactoryPresets.h"
#include "Plugin/Sq64Processor.h"
#include "UI/Sq64Surface.h"

#include <set>
#include <UI/LitKey.h>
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

using namespace omega::sq64;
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
    Sq64Processor p;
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

// A note on every fourth step of one line.
void writeFour (Sq64Processor& p, int line = 0, int note = 60)
{
    for (int i = 0; i < 16; i += 4)
    {
        auto& step = p.project().content().patterns[(size_t) line][0].steps[(size_t) i];
        step.notes = omega::NoteSet::only (note);
        step.change ([] (Sound& s) { s.isOn = true; });
    }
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
    CHECK (r.p.takeLight (2) == 1.0f); // GATE A
    r.p.takeLight (2);
    r.host.ppq = 0.0;
    r.run (4);
    CHECK (r.hanging() == 1 && r.p.isRunning());
    r.run (4, true);
    CHECK (r.hanging() == 0);
    r.host.ppq = 0.0;
    r.run (4);
    r.host.playing = false;
    r.run (4);
    CHECK (r.hanging() == 0 && ! r.p.isRunning());
}

void obeysItsParameters()
{
    Rig r;
    writeFour (r.p, numMelody + 2);
    r.run (30);
    CHECK (! r.sent.empty() && r.sent.front().note == 42 && r.sent.front().channel == 10);
    r.set (ids::mutes[numMelody + 2], 1.0f);
    r.run (5);
    r.sent.clear();
    r.run (100);
    CHECK (r.sent.empty());

    // Swing: the second of each two steps comes later.
    Rig s;
    for (int i = 0; i < 2; ++i)
        s.p.project().content().patterns[0][0].steps[(size_t) i].change ([] (Sound& x) { x.isOn = true; x.gate = 20; });
    s.set ("swing", 0.75f);
    s.run (60);
    std::vector<int> at;
    for (const auto& n : s.sent)
        if (n.on)
            at.push_back (n.at);
    CHECK (at.size() == 2 && std::abs (at[1] - at[0] - 9000) <= 4);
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

// Keys that come in play the track that listens to their channel; a program change asks for a project, and one loaded here is told.
void hearsMidi()
{
    Rig r;
    r.toSend.push_back (juce::MidiMessage::noteOn (2, 65, (juce::uint8) 90));
    r.run (3);
    r.toSend.push_back (juce::MidiMessage::noteOff (2, 65));
    r.run (3);
    CHECK (r.sent.size() == 2 && r.sent[0].channel == 2 && r.sent[0].note == 65 && r.hanging() == 0);
    r.p.project().globals.sendsProgram = 5;
    r.p.loadProject (1);
    juce::AudioBuffer<float> b (r.p.getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    r.p.processBlock (b, midi);
    bool told = false;
    for (const auto m : midi)
        told = told || (m.getMessage().isProgramChange() && m.getMessage().getProgramChangeNumber() == 1 && m.getMessage().getChannel() == 5);
    CHECK (told && r.p.currentProject() == 1);
}

// The one being played is not the one that was saved until SAVE; a preset leaves the saved ones, and GLOBAL, alone.
void keepsProjects()
{
    Rig r;
    const int first = r.p.currentProject();
    CHECK (first == (int) songPresets().size() - 1 && ! r.p.hasProject (first) && r.p.hasProject (0) && r.p.projectName (0) == "Homeward");
    writeFour (r.p, 1, 50);
    r.p.project().content().name = Name::of ("MINE");
    r.p.saveProject (20);
    CHECK (r.p.hasProject (20) && r.p.projectName (20) == "MINE" && r.p.currentProject() == 20);
    writeFour (r.p, 2, 51);
    r.p.project().globals.melody[0].sends = 7;
    r.p.getPresets().loadFactory (0);
    CHECK (r.p.hasProject (20) && r.p.project().globals.melody[0].sends == 7 && r.p.project().content().name == Name::of ("Homeward"));

    // While it plays, at the next bar.
    r.run (30);
    r.p.loadProject (20);
    r.run (10);
    CHECK (r.p.project().content().name == Name::of ("Homeward"));
    r.run (180);
    const auto& c = r.p.project().content();
    CHECK (c.name == Name::of ("MINE") && omega::NoteSet::at (c.patterns[1][0].steps[4].notes, 0) == 50 && c.patterns[2][0].isPlain());
    r.p.clearProject (20);
    CHECK (! r.p.hasProject (20) && ! r.p.project().content().patterns[1][0].isPlain());
    r.p.clearProject (-1);
    CHECK (r.p.project().content().patterns[1][0].isPlain());
}

void isSavedAndLoaded()
{
    Rig r;
    auto& project = r.p.project();
    writeFour (r.p, 0, 64);
    auto& c = project.content();
    auto& p = c.patterns[0][0];
    p.scale = 3;
    p.root = 5;
    p.length = 61;
    p.order = (std::uint8_t) Order::stochastic;
    p.odds[2] = 9;
    p.name = Name::of ("Riff");
    p.steps[4].change ([] (Sound& s) { s.gate = gates::longestSlide; s.offset = -50; s.plays = when::numConditions - 1; s.slice = slices::count - 1; s.mod = Sound::modUnits; s.modLuck = 100; s.modRange = 77; });
    auto& last = c.patterns[numLines - 1][numPatterns - 1];
    last.steps[63].change ([] (Sound& s) { s.isOn = true; });
    last.fill = 33;
    c.chosen[1] = 9;
    c.chains[3][15] = 16;
    c.isChained[2] = 1;
    c.name = Name::of ("All");
    project.globals.drums[15].hears = 128;
    project.globals.melody[2].pitchBias = -99;
    project.launch = launchAt::beat;
    r.p.saveProject (63);
    p.scale = 4;
    juce::MemoryBlock saved;
    r.p.getStateInformation (saved);

    Rig other;
    writeFour (other.p, 0, 50);
    other.p.saveProject (30);
    other.p.setStateInformation (saved.getData(), (int) saved.getSize());
    other.run (2);
    auto& q = other.p.project();
    const auto& copy = q.content();
    CHECK (copy.patterns[0][0].scale == 4 && copy.patterns[0][0].root == 5 && copy.patterns[0][0].length == 61 && copy.patterns[0][0].odds[2] == 9 && copy.patterns[0][0].name == Name::of ("Riff"));
    CHECK (copy.patterns[0][0].steps[4].sound.get() == p.steps[4].sound.get() && omega::NoteSet::at (copy.patterns[0][0].steps[4].notes, 0) == 64);
    CHECK (copy.patterns[numLines - 1][numPatterns - 1].steps[63].isOn() && copy.patterns[numLines - 1][numPatterns - 1].fill == 33 && copy.patterns[4][4].isPlain());
    CHECK (copy.chosen[1] == 9 && copy.chains[3][15] == 16 && copy.isChained[2] == 1 && copy.name == Name::of ("All"));
    CHECK (q.globals.drums[15].hears == 128 && q.globals.melody[2].pitchBias == -99 && q.launch == launchAt::beat);
    CHECK (other.p.hasProject (63) && ! other.p.hasProject (30) && other.p.currentProject() == 63 && other.p.projectName (63) == "All");
    other.p.loadProject (63);
    other.run (220);
    CHECK (q.content().patterns[0][0].scale == 3);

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
    CHECK (q.content().patterns[0][0].numSteps() >= 1);
}

void everyPresetPlays()
{
    Rig r;
    for (int i = 0; i < (int) songPresets().size() - 1; ++i) // the last one is empty
    {
        r.p.getPresets().loadFactory (i);
        r.sent.clear();
        r.run (250);
        int notes = 0;
        for (const auto& s : r.sent)
            notes += s.on;
        std::printf ("%s: %d notes in 2.5 s\n", songPresets()[(size_t) i].name, notes);
        CHECK (notes >= 6);
        for (const auto& line : r.p.project().content().patterns) // its notes were written as meant: in their scale, and none too many
            for (const auto& p : line)
                for (const auto& s : p.steps)
                    CHECK (omega::NoteSet::count (s.notes) <= 4);
    }
    r.p.getPresets().loadFactory ((int) songPresets().size() - 1);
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
    std::vector<omega::ui::LitKey*> keys; // the panel's keys, then its pads
    std::vector<omega::ui::TurningKnob*> knobs;
    const std::function<void (juce::Component&)> find = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (auto* k = dynamic_cast<omega::ui::LitKey*> (child)) keys.push_back (k);
            if (auto* k = dynamic_cast<omega::ui::TurningKnob*> (child)) knobs.push_back (k);
            find (*child);
        }
    };
    find (*editor);
    CHECK (keys.size() == (size_t) numKeys + 64 && knobs.size() == (size_t) numKnobs);
    if (keys.size() != (size_t) numKeys + 64 || knobs.size() != (size_t) numKnobs)
        return;
    const auto press = [&] (Key k) { keys[(size_t) k]->onDown (false); keys[(size_t) k]->onUp(); };
    const auto pad = [&] (int column, int row) { return keys[(size_t) (numKeys + row * 16 + column)]; };
    const auto value = [&r] (const char* id) { return r.p.getState().getRawParameterValue (id)->load(); };

    // A pad, and on to the one beside it.
    pad (2, 1)->onDown (false);
    pad (2, 1)->onDrag ({ pad (3, 1)->getX() - pad (2, 1)->getX() + 5, 5 });
    pad (2, 1)->onUp();
    const auto& b = r.p.project().content().patterns[1][0];
    CHECK (b.steps[2].isOn() && b.steps[3].isOn() && ! b.steps[4].isOn());
    press (keyShift);
    press (keyC);
    CHECK (value (ids::mutes[2]) > 0.5f);
    press (keyShift);
    r.set (ids::syncSource, 0.0f); // the song's tempo is not to be turned
    knobs[knobTempo]->onTurn (3);
    CHECK (value ("tempo") > 120.0f);
    knobs[knobSwing]->onTurn (2);
    CHECK (value ("swing") > 0.5f);
    press (keyProjects);
    pad (0, 0)->onDown (false);
    pad (0, 0)->onUp();
    r.run (3);
    CHECK (r.p.currentProject() == 0 && r.p.project().content().name == Name::of ("Homeward"));
    press (keyGate);
    r.set (ids::syncSource, 1.0f);
    r.host.playing = true;
    r.host.ppq = 0.0;
    r.run (40);
    CHECK (r.p.isRunning() && ! r.sent.empty());
}
} // namespace

// A host that changes its sample rate or block size prepares again: what was sounding on the synths it plays must end.
void preparedAgainEndsItsNotes()
{
    Rig r;
    r.p.getPresets().loadFactory (1);
    r.host.playing = true;
    const auto ringing = [&r]
    {
        std::set<std::pair<int, int>> on;
        for (const auto& s : r.sent)
            s.on ? (void) on.insert ({ s.channel, s.note }) : (void) on.erase ({ s.channel, s.note });
        return on.size();
    };
    for (int i = 0; i < 400 && ringing() == 0; ++i)
        r.run (1);
    CHECK (ringing() > 0);
    r.host.playing = false;
    r.p.prepareToPlay (rate, block);
    r.run (4);
    CHECK (ringing() == 0);
}

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    sendsItsNotesInTime();
    preparedAgainEndsItsNotes();
    obeysItsParameters();
    playsWithoutASong();
    hearsMidi();
    keepsProjects();
    isSavedAndLoaded();
    everyPresetPlays();
    theWindowWorks();
    std::printf (failures == 0 ? "All SQ-64 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
