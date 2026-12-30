// Unit tests for what the OXI ONE MKII's pads, keys and knobs do: no window and no JUCE, run by CTest.

#include "UI/OxiOneSurface.h"

#include <Tests/NoDialogs.h>
#include <Sequencer/Random.h>

#include <cstdio>
#include <random>

namespace
{
using namespace omega::oxione;
int failures = 0;

void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "pass" : "FAIL", what);
    std::fflush (stdout);
    failures += ok ? 0 : 1;
}

struct Rig : OxiOneSurface::Device
{
    Project project;
    double bpm = 120.0;
    int sync = 0, plays = 0, stops = 0, changes = 0;
    bool running = false;
    std::array<bool, numSequencers> muted {};
    std::array<int, numSequencers> transpose {};
    OxiOneSurface surface { project, *this };

    double tempo() const override { return bpm; }
    void setTempo (double t) override { bpm = t; }
    bool followsSong() const override { return sync == 1; }
    int syncSource() const override { return sync; }
    void setSyncSource (int s) override { sync = s; }
    bool isMuted (int s) const override { return muted[(size_t) s]; }
    void setMuted (int s, bool on) override { muted[(size_t) s] = on; }
    int transposeOf (int s) const override { return transpose[(size_t) s]; }
    void setTranspose (int s, int by) override { transpose[(size_t) s] = by; }
    void pressPlay() override { ++plays; running = ! running; }
    void stop() override { ++stops; running = false; }
    bool isRunning() const override { return running; }
    int playingStep (int, int) const override { return running ? 5 : -1; }
    void changed() override { ++changes; }

    void press (Key k, bool held = false, double at = 0.0) { surface.keyDown (k, held, at); surface.keyUp (k); }
    void withShift (Key k) { press (keyShift); press (k); }
    void pad (int column, int row, bool held = false) { surface.padDown (column, row, held); surface.padUp(); }
    Pattern& pattern (int s = 0) { return project.playing.edited ((size_t) s); }
    Step& step (int at, int row = 0, int s = 0) { return pattern (s).steps[(size_t) row][(size_t) at]; }
    void mode (int s, Mode wanted) // SHIFT and its key, turn the fourth knob, push it
    {
        withShift ((Key) (keySeq1 + s));
        surface.turn (3, (int) wanted - (int) pattern (s).getMode());
        surface.tap (3);
        press (keyBack);
    }
};

void aPadIsANote()
{
    Rig r;
    r.pad (3, 7);
    check (r.step (3).isOn() && Notes::at (r.step (3).notes, 0) == 48 && r.surface.padColour (3, 7) != 0, "the lowest row is the root");
    r.pad (3, 5);
    check (Notes::count (r.step (3).notes) == 1 && Notes::at (r.step (3).notes, 0) > 48, "one note to a step");
    r.pad (3, 5);
    check (! r.step (3).isOn(), "pressed again, it goes");
    r.surface.padDown (4, 6);
    r.surface.padDrag (6, 6);
    r.surface.padUp();
    check (r.step (4).getSound().gate == gate::tie && r.step (5).getSound().gate == gate::tie && r.step (6).isOn() && r.step (6).getSound().gate <= gate::longest, "dragged along, it is tied");
    r.press (keyUndo);
    check (! r.step (4).isOn() && ! r.step (6).isOn(), "one UNDO takes a drag back");
    r.withShift (keyUndo);
    check (r.step (4).isOn() && r.step (6).isOn(), "and REDO brings it again");
    r.press (key32);
    r.pad (0, 7);
    check (r.step (16).isOn(), "the second page is steps 17 to 32");
    r.press (key32);
    r.pad (0, 7);
    check (r.step (80).isOn(), "pressed twice, 81 to 96");
}

void chordsAndDrums()
{
    Rig r;
    r.mode (0, Mode::poly);
    r.pad (0, 7);
    r.pad (0, 5);
    r.pad (0, 3);
    check (r.pattern().getMode() == Mode::poly && Notes::count (r.step (0).notes) == 3, "POLY holds a chord");
    r.mode (1, Mode::multitrack);
    check (r.surface.selected() == 1 && r.pattern (1).rows() == 8, "a mode is chosen with the fourth knob");
    r.pad (2, 7);
    r.pad (4, 5); // the third line
    check (r.step (2, 0, 1).isOn() && r.step (4, 2, 1).isOn() && Notes::at (r.step (4, 2, 1).notes, 0) == 38, "eight lines, each its own note");
    r.mode (2, Mode::player);
    check (r.pattern (2).getMode() == Mode::mono, "a mode that is not made yet changes nothing");

    r.mode (3, Mode::chord);
    r.press (keyKeyboard);
    r.pad (12, 1); // a seventh
    r.pad (14, 1); // turned once
    r.pad (15, 6); // spread by two
    r.pad (2, 7);  // on D
    r.pad (5, 0, true); // kept in the sixth place
    r.pad (12, 0);
    check (r.project.keptChords[5] != 0 && Project::rootOf (r.project.keptChords[5]) == 38, "a chord is kept");
    r.pad (5, 0);
    check (Chord::from (r.project.handChord).type == 1 && Chord::from (r.project.handChord).spread == 2, "and comes back");
    r.press (keyKeyboard);
    r.pad (0, 7);
    const auto placed = r.step (0, 0, 3).getChord();
    check (r.step (0, 0, 3).isOn() && placed.type == 1 && placed.voicing == 1, "a step takes the last chord");
    r.withShift (keyStep);
    r.surface.turn (3, 25);
    check (r.step (0, 0, 3).getChord().strum == 25 && r.surface.screen().fields.size() == 5, "its own page: strum");
}

void ends()
{
    Rig r;
    r.press (keyEnd);
    r.pad (6, 0);
    check (r.pattern().tracks[0].length() == 7 && ! r.step (6).isOn(), "END, then the last step");
    r.pad (6, 0);
    check (r.step (6).isOn(), "and it is let go");
    r.press (keyInit);
    r.pad (2, 0);
    check (r.pattern().tracks[0].first() == 2 && r.pattern().tracks[0].length() == 5, "INIT, then the first");
    r.withShift (keyInit);
    check (r.pattern().tracks[0].beats() == 0.125, "with SHIFT, twice as fast");
    r.withShift (keyEnd);
    r.withShift (keyCopy);
    check (r.pattern().tracks[0].length() == 10 && r.step (11).isOn(), "DUPLICATE");
    r.withShift (keyPage);
    check (r.pattern().tracks[0].length() == 20 && r.pattern().tracks[0].beats() == 0.125, "EXPAND");
    r.withShift (keyLfo);
    check (r.pattern().tracks[0].length() == 10 && r.pattern().tracks[0].beats() == 0.25, "CONDENSE");
}

void settingsOfAStep()
{
    Rig r;
    r.pad (0, 7);
    r.pad (1, 7);
    r.surface.padDown (1, 7, true); // held with the right button
    r.surface.padUp();
    r.surface.turn (0, 20);
    r.surface.turn (3, -50);
    check (r.step (1).getSound().velocity == 95 && r.step (1).getSound().trig == 50 && r.step (0).getSound().velocity == 75, "a held step's own velocity and chance");
    check (! r.surface.screen().isHome && r.surface.screen().fields.size() == 4, "its page is up");
    r.press (keyPage);
    r.surface.turn (0, 2);
    check (r.step (1).getSound().repeats == 3, "PAGE: repeats");
    r.surface.tap (0);
    r.surface.turn (0, 30);
    check (r.step (1).getClimb().ramp == 30, "a push turns to the setting below");
    r.press (keyBack);
    r.surface.turn (0, 5);
    check (r.step (0).getSound().velocity == 80 && r.step (1).getSound().velocity == 100, "with none held, all of them");
    r.surface.tap (0); // the bars
    r.surface.padDown (0, 0);
    r.surface.padDrag (1, 4);
    r.surface.padDrag (2, 4);
    r.surface.padUp();
    check (r.step (0).getSound().velocity == 127 && r.step (1).getSound().velocity == 64 && ! r.step (2).isOn(), "bars of velocity, dragged across");
}

void savesAndLoads()
{
    Rig r;
    r.pad (0, 7);
    r.press (keySave);
    r.pad (4, 0);
    r.press (keyBack);
    r.pad (1, 7);
    r.press (keyLoad);
    check (r.surface.padColour (4, 0) != r.surface.padColour (5, 0), "a full place is lit");
    r.pad (4, 0);
    check (r.step (0).isOn() && ! r.step (1).isOn(), "loaded as it was saved");
    r.pad (9, 2);
    check (r.surface.selected() == 2 && ! r.step (0, 0, 2).isOn() && r.pattern (2).tracks[0].channel == 2, "an empty place is a fresh pattern on the same channel");
    r.press (keyShift);
    r.pad (4, 0);
    check (r.project.saved[0][4] != nullptr, "SHIFT while loading clears nothing");
    r.press (keySave);
    r.press (keyShift);
    r.pad (4, 0);
    check (r.project.saved[0][4] == nullptr, "while saving, it clears the place");
}

void copies()
{
    Rig r;
    r.pad (0, 7);
    r.press (keyCopy);
    r.press (keySeq1);
    r.press (keyPaste);
    r.press ((Key) (keySeq1 + 5));
    check (r.step (0, 0, 5).isOn() && r.pattern (5).tracks[0].channel == 5, "a sequencer pasted keeps its channel");
    r.press (keySeq1);
    r.press (keyCopy);
    r.pad (0, 0);
    r.press (keyPaste);
    r.pad (9, 0);
    check (Notes::at (r.step (9).notes, 0) == 48 && Notes::at (r.step (0).notes, 0) == 48, "a step pasted elsewhere; copying it changes nothing");
    r.press (keyCopy);
    r.press (key16);
    r.press (keyPaste);
    r.press (key48);
    check (r.step (32).isOn() && r.step (41).isOn(), "a page");
    r.withShift (keyPaste);
    check (! r.step (0).isOn() && ! r.step (32).isOn(), "CLEAR");
}

void theOtherKeys()
{
    Rig r;
    r.press (keyMute);
    r.press ((Key) (keySeq1 + 3));
    r.pad (0, 7);
    check (r.muted[3] && r.surface.selected() == 0 && r.step (0).getSound().muted, "MUTE: a sequencer, and a step");
    r.press (keyMute);
    check (r.surface.keyLight ((Key) (keySeq1 + 3)) == OxiOneSurface::Light::off, "a muted one is dark");
    r.press (keyPlay);
    r.press (keyStop);
    check (r.plays == 1 && r.stops == 1, "PLAY and STOP");
    r.withShift (keyPlay);
    for (int i = 0; i < 4; ++i)
    {
        r.press (keyShift);
        r.press (keyPlay, false, 10.0 + i * 0.6);
    }
    check (std::abs (r.bpm - 100.0) < 0.01, "TAP");
    r.press (keyShift);
    r.surface.turn (0, 5);
    r.surface.turn (2, 3);
    check (std::abs (r.bpm - 105.0) < 0.01 && r.pattern().scale == 3, "SHIFT and the knobs: tempo and scale");
    r.press (keyShift);
    r.surface.holdShift (true);
    r.press (keyGen);
    r.surface.holdShift (false);
    r.pad (10, 4);
    check (r.project.gates[2].sequencer == 5, "CV GATE: which sequencer a socket plays");
    r.press (keyBack);
    r.press (keyBack);
    r.press (keyKeyboard);
    Action a;
    while (r.project.actions.pop (a)) {}
    r.surface.padDown (4, 7);
    check (r.project.actions.pop (a) && a.what == Action::noteOn && a.note == 40, "the pads as keys");
    r.surface.padUp();
    check (r.project.actions.pop (a) && a.what == Action::noteOff && a.note == 40, "and let go");
}

void generators()
{
    Rig r;
    const auto pattern = [&r] { std::string s; for (int i = 0; i < 16; ++i) s += r.step (i).isOn() ? 'x' : '.'; return s; };
    r.press (keyGen);
    r.surface.turn (1, -1); // three pulses in sixteen
    check (pattern() == "x.....x....x....", "GEN spreads pulses");
    r.surface.turn (2, 2);
    check (pattern() == "..x.....x....x..", "and turns them");
    r.press (keyPage);
    r.surface.tap (1);
    r.surface.turn (1, 4); // the second layer: accents
    int strong = 0;
    for (int i = 0; i < 16; ++i)
        strong += r.step (i).isOn() && r.step (i).getSound().velocity > 100;
    check (pattern() == "..x.....x....x.." && strong >= 1 && strong < 3, "the second layer accents");
    r.press (keyUndo);
    r.press (keyUndo);
    r.press (keyUndo);
    check (pattern() == "................", "UNDO takes each back");
    r.press (keyBack);

    r.withShift (keyRandom);
    r.surface.turn (3, 10);
    const auto one = pattern();
    r.surface.tap (3);
    check (one != "................" && pattern() != one, "RANDOM writes a pattern, and another");
    bool inScale = true;
    r.press (keyBack);
    r.press (keyShift);
    r.surface.turn (2, 1); // major
    r.press (keyShift);
    r.withShift (keyRandom);
    r.surface.tap (3);
    for (int i = 0; i < 16; ++i)
        inScale = inScale && (! r.step (i).isOn() || r.pattern().scaleOnRoot().has (Notes::at (r.step (i).notes, 0)));
    check (inScale, "in the scale");
    r.surface.turn (3, -200); // Flip, of what was there when the page was opened
    r.press (keyBack);
    r.press (keyRandom);
    r.surface.turn (0, 30);
    check (r.pattern().wander.velocity == 30 && r.surface.screen().fields.size() == 7, "RANDOM alone: playing it differently");
}

void luckArpsAndMatrix()
{
    Rig r;
    r.pad (0, 7);
    r.mode (0, Mode::stochastic);
    r.pad (4, 1); // E, seven of eight
    r.pad (7, 7); // G, one
    r.pad (7, 7); // and none
    r.pad (12, 3); // an octave up as well
    r.pad (14, 7);
    r.pad (14, 7);
    const auto& tune = r.pattern().tune;
    check (tune.notes[4] == 7 && tune.notes[7] == 0 && tune.octaves == 0x18 && tune.newPitch == 0, "STCH: the pads say what is likely");
    r.step (1).changeSound ([] (Sound& s) { s.muted = true; });
    r.step (1).notes = Notes::only (50);
    r.mode (0, Mode::mono);
    check (r.step (0).isOn() && ! r.step (1).isOn(), "its tune can be kept, its rests as rests");

    r.press (keyArp);
    r.surface.turn (0, 3);
    check (r.pattern().keyArp.type == 3 && r.surface.screen().title == "SEQ1 Key Arp 1/2", "ARP for the keys");
    r.withShift (keyArp);
    check (r.project.latch == 1, "and LATCH");
    r.pad (12, 2);
    check (r.project.roll == 3, "a roll is chosen on the thirteenth column");
    r.press (keyBack);
    r.press (keyBack);
    r.mode (1, Mode::poly);
    r.press (keyArp);
    r.surface.turn (0, 1);
    check (r.pattern (1).gridArp.type == 1 && r.pattern (1).keyArp.type == 0, "and from the steps of POLY, for its chords");

    r.mode (2, Mode::matriceal);
    auto& matrix = r.pattern (2).matrix;
    r.pad (5, 1); // the second track's sixth step
    r.pad (5, 7);
    r.pad (5, 4); // its notes
    r.pad (6, 0);
    r.surface.turn (0, 5);
    r.surface.turn (1, -40);
    check (matrix[1].lanes[Lane::trigger].steps[5].value == 1 && matrix[1].lanes[Lane::note].steps[2].value == 5 && matrix[1].lanes[Lane::note].steps[2].chance == 60
               && matrix[1].lanes[Lane::note].steps[3].value == 0, "MATR: a trigger, and the note of the step that is held");
    r.pad (5, 4);
    r.pad (5, 4); // over all the pads
    r.pad (9, 2);
    check (matrix[1].lanes[Lane::note].steps[9].value == 5, "a lane drawn over all the pads");
    r.press (keyEnd);
    r.pad (11, 0);
    check (matrix[1].lanes[Lane::note].end == 11, "with an end of its own");
    r.press (keyBack);
    r.press (keyUndo);
    check (r.pattern (2).matrix[1].lanes[Lane::note].end == 15, "UNDO takes it back");
    r.pad (0, 4 - 0);
    r.pad (0, 7);
    r.press (keyGen);
    r.surface.turn (1, 4);
    int triggers = 0;
    for (const auto& s : r.pattern (2).matrix[0].lanes[Lane::trigger].steps)
        triggers += s.value;
    check (triggers == 8, "GEN writes the triggers");

    r.press (keySeq1);
    r.press (keyBack);
    r.press (keyShift);
    r.surface.turn (2, -1);
    r.surface.turn (3, 2);
    check (r.pattern (0).leader == 4 && r.surface.screen().scale == "HARMON-SEQ4", "SCAL below its first: another sequencer's chords, and ROOT says whose");
    r.surface.turn (2, 1);
    check (r.pattern (0).leader == 0, "and back");
    r.press (keyShift);

    r.mode (3, Mode::multitrack);
    r.press (keyGen);
    r.press (keyPage);
    r.press (keyPage);
    r.surface.turn (0, 60);
    check (r.pattern (3).drums.density[0] == 60 && ! r.step (0, 0, 3).isOn(), "drums made up while it plays write nothing");
}

void lanesAreDrawn()
{
    Rig r;
    r.press (keyMod);
    r.pad (2, 0);
    r.pad (3, 4);
    auto& lane = r.pattern().mods[0];
    check (lane.steps[2] == 100 && lane.steps[3] == 50 && r.surface.padColour (2, 0) != r.surface.padColour (4, 0), "a lane is drawn from the bottom up");
    r.press (keyShift);
    r.surface.padDown (5, 3);
    r.surface.padDrag (6, 7);
    r.surface.padUp();
    check (lane.steps[5] == -50 && lane.steps[6] == -100 && lane.low < 0, "with SHIFT from the top down, along the drag");
    r.pad (7, 7); r.pad (7, 7);
    check (lane.steps[7] == 0, "its lowest pad pressed again is nothing");
    r.press (keyUndo);
    check (r.pattern().mods[0].steps[7] != 0, "and can be undone");
    r.surface.tap (2);
    r.surface.turn (2, 10);
    check (r.pattern().mods[2].offset == 10, "a knob moves its whole lane");
    r.surface.tap (2);
    r.surface.turn (2, 7);
    check (r.pattern().mods[6].offset == 7, "pushed again, the lane four further on");
    r.press (keyPage);
    r.surface.turn (0, 1);
    check (r.pattern().mods[6].to[0] == (int) ModTo::velocity, "PAGE: what it moves");
    r.press (keyPage); r.press (keyPage);
    r.pad (1, 0, true);
    r.surface.turn (2, 33);
    check (r.pattern().mods[6].steps[1] == 33, "a step held is set by the knob");
    r.press (keyBack);
    r.press (keyMod);
    r.press (keyEnd);
    r.pad (7, 3);
    check (r.pattern().mods[6].linked == 0 && r.pattern().mods[6].end == 7 && r.pattern().tracks[0].end == 15, "END makes the lane's own length");
    r.withShift (keyPaste);
    check (r.pattern().mods[6].steps[1] == 0, "SHIFT and PASTE clear the lane only");
    r.press (keyLfo);
    r.surface.turn (0, 2);
    r.press (keyPage);
    r.surface.turn (0, 5);
    check (r.pattern().lfos[0].wave == waves::steps && r.pattern().lfos[1].wave == waves::sine, "two LFOs, a page each");
    r.withShift (keyMod);
    r.surface.turn (1, 3);
    check (r.project.inputs[0].to == (int) ModTo::octave, "SHIFT and MOD: what an input moves");
}

// Thousands of presses and turns, whatever they are: nothing out of range, nothing that does not fit the screen.
void anythingAtAll()
{
    Rig r;
    std::mt19937 random (5);
    const auto upTo = [&random] (int n) { return (int) (random() % (unsigned) n); };
    bool inRange = true, fits = true;
    for (int i = 0; i < 40000; ++i)
    {
        switch (upTo (5))
        {
            case 0: r.surface.padDown (upTo (16), upTo (8), upTo (6) == 0); break;
            case 1: r.surface.padDrag (upTo (16), upTo (8)); break;
            case 2: r.surface.padUp(); break;
            case 3: r.press ((Key) upTo (numKeys), upTo (6) == 0, i * 0.3); break;
            default: upTo (4) == 0 ? r.surface.tap (upTo (4)) : r.surface.turn (upTo (4), upTo (41) - 20); break;
        }
        const auto s = r.surface.screen();
        const size_t most = s.fields.size() <= 3 ? 7 : 5;
        for (const auto& f : s.fields)
            if (f.name.size() > most || f.value.size() > most)
            {
                if (fits)
                    std::printf ("  too long: %s, %s (%s)\n", f.name.c_str(), f.value.c_str(), s.title.c_str());
                fits = false;
            }
        if (s.message.size() > 21 || s.title.size() > 20 || s.division.size() + s.scale.size() > 19 || s.mode.size() + s.source.size() > 19)
        {
            if (fits)
                std::printf ("  too long: %s | %s | %s %s | %s %s\n", s.message.c_str(), s.title.c_str(), s.division.c_str(), s.scale.c_str(), s.mode.c_str(), s.source.c_str());
            fits = false;
        }
        for (int c = 0; c < 16; ++c)
            (void) r.surface.padColour (c, i & 7);
        (void) r.surface.padHint (i & 15, i & 7);
        const auto& p = r.pattern (r.surface.selected());
        for (int row = 0; row < p.rows(); ++row)
            inRange = inRange && p.tracks[(size_t) row].first() + p.tracks[(size_t) row].length() <= maxSteps && p.tracks[(size_t) row].init <= p.tracks[(size_t) row].end;
        Action a;
        while (r.project.actions.pop (a))
            inRange = inRange && a.note < 128;
    }
    check (inRange, "everything stays in range");
    check (fits, "everything fits the screen");
}
} // namespace

int main()
{
    aPadIsANote();
    chordsAndDrums();
    ends();
    settingsOfAStep();
    savesAndLoads();
    copies();
    theOtherKeys();
    generators();
    luckArpsAndMatrix();
    lanesAreDrawn();
    anythingAtAll();
    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
