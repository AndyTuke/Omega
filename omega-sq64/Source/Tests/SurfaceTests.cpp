// Unit tests for what the SQ-64's pads, keys and knobs do: no window and no JUCE, run by CTest.

#include "UI/Sq64Surface.h"

#include <Tests/NoDialogs.h>

#include <cstdio>
#include <random>

namespace
{
using namespace omega::sq64;
using omega::NoteSet;
int failures = 0;

void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "pass" : "FAIL", what);
    std::fflush (stdout);
    failures += ok ? 0 : 1;
}

struct Rig : Sq64Surface::Device
{
    std::unique_ptr<Project> held = std::make_unique<Project>();
    Project& project = *held;
    double bpm = 120.0, swings = 50.0;
    int sync = 0, plays = 0, stops = 0, changes = 0, loaded = -1, now = 0;
    bool running = false;
    std::array<bool, numLines> muted {};
    std::array<bool, numProjects> has {};
    std::vector<int> emptied;
    Sq64Surface surface { project, *this };

    double tempo() const override { return bpm; }
    void setTempo (double t) override { bpm = t; }
    bool followsSong() const override { return sync == 1; }
    double swing() const override { return swings; }
    void setSwing (double s) override { swings = s; }
    int syncSource() const override { return sync; }
    void setSyncSource (int s) override { sync = s; }
    bool isMuted (int l) const override { return muted[(size_t) l]; }
    void setMuted (int l, bool on) override { muted[(size_t) l] = on; }
    void pressPlay() override { ++plays; running = ! running; }
    void stop() override { ++stops; running = false; }
    bool isRunning() const override { return running; }
    bool hasProject (int s) const override { return has[(size_t) s]; }
    int currentProject() const override { return now; }
    std::string projectName (int s) const override { return has[(size_t) s] ? "SONG" : ""; }
    void loadProject (int s) override { loaded = now = s; }
    void saveProject (int s) override { has[(size_t) s] = true; now = s; }
    void clearProject (int s) override { emptied.push_back (s); }
    void changed() override { ++changes; }

    void press (Key k, bool holds = false, double at = 0.0) { surface.keyDown (k, holds, at); surface.keyUp (k); }
    void pad (int column, int row, bool holds = false) { surface.padDown (column, row, holds); surface.padUp(); }
    void shifted (int column, int row) { press (keyShift); pad (column, row); press (keyShift); }
    Pattern& pattern (int l, int which = 0) { return project.content().patterns[(size_t) l][(size_t) which]; }
    Step& step (int l, int at) { return pattern (l).steps[(size_t) at]; }
    std::vector<Action> asked() { std::vector<Action> all; Action a; while (project.actions.pop (a)) all.push_back (a); return all; }
};

void everyBarFromTheKeyboard()
{
    Rig r;
    r.pattern (0).length = 64;
    r.press (keyA); // track A on all the pads
    r.press (keyPitch); r.press (keyPitch); // the keyboard
    const auto dark = r.surface.keyLight (keyBar2);
    r.press (keyBar2);
    check (r.surface.keyLight (keyBar2) != dark, "in the keyboard view the four keys choose the bar, however many pads the track had");
}

void gates_()
{
    Rig r;
    r.pad (3, 0); r.pad (5, 1); r.pad (0, 3);
    check (r.step (0, 3).isOn() && r.step (1, 5).isOn() && r.step (3, 0).isOn() && r.step (0, 3).notes == NoteSet::only (60) && r.surface.padColour (3, 0) != 0 && r.surface.padColour (4, 0) == 0, "a pad is a step of its row's track");
    r.pad (3, 0);
    check (! r.step (0, 3).isOn(), "pressed again it is off");
    r.surface.padDown (0, 2); r.surface.padDrag (1, 2); r.surface.padDrag (2, 2); r.surface.padUp();
    check (r.step (2, 0).isOn() && r.step (2, 1).isOn() && r.step (2, 2).isOn(), "dragged along, all of them");
    r.press (keyBar2);
    r.pad (0, 0);
    check (! r.step (0, 16).isOn(), "beyond its end there is nothing");
    r.pattern (0).length = 64;
    r.pad (0, 0);
    check (r.step (0, 16).isOn(), "the second bar is steps 17 to 32");
    r.press (keyA);
    r.pad (15, 3);
    check (r.step (0, 63).isOn() && r.surface.screen().line.starts_with ("A PTN1"), "a track on all the pads has its 64 steps");
    r.press (keyA);
    r.press (keyD, true); r.pad (1, 1);
    r.pad (2, 0);
    check (r.step (numMelody + 5, 2).isOn(), "D held chooses the drum");
    r.press (keyGate, true); r.pad (2, 0);
    check (r.step (numMelody + 5, 2).getSound().gate == gates::tie, "GATE held ties a step");
}

void knobs_()
{
    Rig r;
    r.surface.turn (knobParam1, -4);
    check (r.pattern (0).numSteps() == 12, "PARAM1 is the length");
    r.press (keyShift);
    r.surface.turn (knobParam1, 1);
    r.press (keyShift);
    check (r.pattern (0).numSteps() == 16, "with SHIFT by the beat");
    r.pad (0, 0);
    r.surface.turn (knobParam2, 1);
    check (! r.step (0, 0).isOn() && r.step (0, 1).isOn(), "PARAM2 turns it round");
    r.pad (1, 0, true);
    r.surface.turn (knobParam1, 60); r.surface.turn (knobParam2, -10); r.surface.turn (knobParam3, -1); r.surface.turn (knobParam4, 3);
    const auto s = r.step (0, 1).getSound();
    check (s.gate == 110 && s.offset == -10 && s.plays == 95 && slices::number (s.slice) == 4 && r.step (0, 1).isOn(), "with a step held, its length, place, chance and slices");
    const auto screen = r.surface.screen();
    check (screen.fields[0].name == "LEN" && screen.fields[0].value == "SL9" && screen.fields[3].value == "4FLT", "and the display says so");
    r.press (keyMod);
    r.pad (1, 0);
    r.surface.turn (knobParam1, -100); r.surface.turn (knobParam3, 30);
    check (r.step (0, 1).getSound().mod == 100 && r.step (0, 1).getSound().modLuck == 30, "MOD: its value and how often it strays");
    r.press (keyPitch);
    r.pad (1, 0);
    r.surface.turn (knobParam1, 4);
    check (r.step (0, 1).notes == NoteSet::only (64), "PITCH: its note");
    r.surface.turn (knobParam2, 1); r.surface.turn (knobParam1, 1); r.surface.turn (knobParam1, 3);
    check (NoteSet::count (r.step (0, 1).notes) == 2, "and one more");
    r.surface.turn (knobParam4, 1);
    check (NoteSet::has (r.step (0, 1).notes, 76), "turned over");
    r.pad (1, 0);
    r.surface.turn (knobParam3, 2);
    check (r.pattern (0).scale == 2, "nothing held: the scale of them all");
    r.press (keyB);
    r.surface.turn (knobTempo, 2); r.surface.turn (knobSwing, 5);
    check (r.pattern (1).division == sixteenths + 2 && r.pattern (1).swing == 55 && r.bpm == 120.0, "with a track chosen, TEMPO and SWING are its own");
    r.press (keyB);
    r.surface.turn (knobTempo, 5); r.surface.turn (knobSwing, 5);
    check (r.bpm == 125.0 && r.swings == 55.0, "without one, the project's");
    for (int i = 0; i < 4; ++i)
        r.press (keyTap, false, 1.0 + i * 0.5);
    check (std::abs (r.bpm - 120.0) < 0.01, "TAP");
}

void shifts()
{
    Rig r;
    r.shifted (4, 0); r.shifted (5, 1); r.shifted (6, 2); r.shifted (14, 0); r.shifted (8, 1); r.shifted (12, 1);
    check (r.pattern (0).isReversed == 1 && r.pattern (1).getOrder() == Order::bounce && r.pattern (2).getOrder() == Order::stochastic && r.pattern (0).isFree == 1 && r.pattern (1).division == 1, "SHIFT: the words under the pads, a row for each track");
    r.shifted (2, 1);
    check (r.muted[numMelody + 6], "and the drums' mutes");
    r.press (keyShift); r.press (keyB); r.press (keyD); r.press (keyShift);
    check (r.muted[1] && r.muted[numMelody] && r.muted[numLines - 1], "and the tracks'");
    r.pad (0, 0);
    r.shifted (15, 0);
    const bool gone = ! r.step (0, 0).isOn();
    r.shifted (15, 0);
    check (gone && r.step (0, 0).isOn(), "CLEAR, and again takes it back");
    r.shifted (13, 0);
    const auto all = r.asked();
    check (! all.empty() && all.back().what == Action::resync, "RESYNC");
    // Step Copy
    r.pad (0, 0, true); r.pad (1, 0, true);
    r.press (keyShift);
    r.pad (4, 1);
    check (r.step (1, 4).isOn() && r.step (1, 4).notes == r.step (0, 0).notes, "SHIFT with steps held copies them");
    r.pad (0, 0, true); r.press (keyShift); r.pad (4, 3);
    check (! r.step (numMelody, 4).isOn(), "but not to the drums");
}

void keyboard()
{
    Rig r;
    r.press (keyPitch); r.press (keyPitch);
    r.surface.padDown (4, 3);
    auto a = r.asked();
    check (a.size() == 1 && a[0].what == Action::noteOn && a[0].first == 52, "the keyboard plays");
    r.surface.padUp();
    a = r.asked();
    check (a.size() == 1 && a[0].what == Action::noteOff && a[0].first == 52, "and stops");
    r.pad (2, 0); r.pad (0, 3); r.pad (7, 3);
    check (r.asked().empty() && NoteSet::count (r.step (0, 2).notes) == 2 && r.step (0, 2).isOn(), "with a step chosen it writes a chord into it");
    r.pad (0, 3); r.pad (7, 3);
    check (! r.step (0, 2).isOn(), "and takes it out again");
    r.project.globals.keyboard = (std::uint8_t) Keyboard::iso;
    r.pad (2, 0);
    r.surface.padDown (0, 2); r.surface.padUp();
    a = r.asked();
    check (a.size() == 2 && a[0].first == 53, "ISO: a row is a fourth higher");
    r.press (keyD);
    r.pad (1, 1);
    a = r.asked();
    check (a.size() == 2 && a[0].line == numMelody + 5, "the drum pads");
    r.press (keyRec); r.press (keyB);
    check (r.project.stepLine == 1 && r.project.stepAt == 0, "REC while stopped, and a track: step by step");
    r.press (keyRec);
    check (r.project.stepAt == 1, "REC is a rest");
    r.press (keyPlay);
    check (r.project.stepAt == 2 && r.plays == 0, "PLAY the next step");
    r.press (keyStop);
    check (r.project.stepLine == -1 && r.stops == 0, "and STOP leaves");
}

void others()
{
    Rig r;
    r.press (keyLoop);
    r.pad (2, 0); r.pad (5, 0);
    check (r.project.loops[0].steps == 0b111100, "a loop from here to there");
    r.pad (5, 0);
    check (r.project.loops[0].steps == 0, "the last again lets go");
    r.surface.turn (knobParam3, 1); r.pad (1, 1); r.pad (9, 1);
    check (r.project.loops[1].steps == 0b1000000010, "SELECT: any steps");
    r.press (keyPatterns);
    r.pad (3, 1);
    auto a = r.asked();
    check (a.size() == 1 && a[0].what == Action::playPattern && a[0].line == 1 && a[0].first == 3, "a pattern of one track");
    r.pad (3, 3);
    check (r.asked().size() == 16, "and of all the drums");
    r.step (0, 0).change ([] (Sound& s) { s.isOn = true; });
    r.surface.turn (knobParam1, 1); r.pad (7, 0); r.press (keyBar1);
    check (r.pattern (0, 7).steps[0].isOn(), "COPY, and 1 for yes");
    r.surface.turn (knobParam1, 1); r.pad (7, 0); r.press (keyBar4);
    check (r.pattern (0, 7).steps[0].isOn(), "CLEAR, and 4 for no");
    r.pad (7, 0); r.press (keyBar1);
    const bool gone = ! r.pattern (0, 7).steps[0].isOn();
    r.pad (7, 0);
    check (gone && r.pattern (0, 7).steps[0].isOn(), "and yes, and back");
    r.press (keyShift); r.press (keyPatterns);
    r.surface.turn (knobParam1, 1);
    r.pad (0, 2); r.pad (4, 2); r.pad (5, 2); r.pad (1, 2);
    const auto& c = r.project.content();
    check (c.chains[2][0] == 5 && c.chains[2][1] == 2 && c.lengthOf (2) == 2 && c.isChained[2] == 1, "a chain of two");
    r.surface.turn (knobParam1, 1); r.pad (0, 2);
    check (c.lengthOf (2) == 1 && c.chains[2][0] == 2, "one taken out");
    r.press (keyProjects);
    r.pad (1, 0);
    check (r.loaded == -1, "an empty project is not loaded");
    r.surface.turn (knobParam1, 1); r.pad (1, 0); r.surface.turn (knobParam3, 2); r.press (keyBar1);
    check (r.has[1] && Name::letter (r.project.content().name, 0) == 'B', "SAVE, with a name");
    r.surface.turn (knobParam1, 1); r.pad (1, 0); r.press (keyBar2);
    check (r.emptied == std::vector<int> { -1 }, "INIT: the one that plays");
    r.press (keyControl);
    r.surface.padDown (0, 3);
    a = r.asked();
    r.surface.padUp();
    check (a.size() == 1 && a[0].what == Action::controlNote && r.asked().size() == 1, "CONTROL pads send notes");
    r.surface.turn (knobParam2, 30);
    a = r.asked();
    check (a.size() == 1 && a[0].first == 17 && a[0].second == 30, "and its knobs controllers");
    r.press (keyGlobal);
    r.surface.turn (knobParam1, 1);
    check (r.sync == 1, "GLOBAL: the clock");
    r.press (keyA); r.pad (9, 0); r.surface.turn (knobParam1, 4);
    check (r.project.globals.melody[0].sends == 4, "and a track's channel");
    r.press (keyD); r.pad (2, 0); r.pad (9, 0); r.surface.turn (knobParam2, 1);
    check (r.project.globals.drums[2].note == 43, "and a drum's note");
}

void anything()
{
    Rig r;
    std::mt19937 random (7);
    const auto any = [&random] (int n) { return (int) (random() % (unsigned) n); };
    bool fine = true;
    for (int turn = 0; turn < 40000; ++turn)
    {
        switch (any (7))
        {
            case 0: r.press ((Key) any (numKeys), any (5) == 0, turn * 0.1); break;
            case 1: r.surface.turn (any (numKnobs), any (41) - 20); break;
            case 2: r.surface.padDown (any (16), any (4), any (4) == 0); r.surface.padDrag (any (16), any (4)); r.surface.padUp(); break;
            case 3: r.project.patternOn[(size_t) any (numLines)] = (std::int8_t) any (numPatterns); r.project.stepOn[(size_t) any (numLines)] = (std::int8_t) (any (65) - 1); break;
            case 4: r.surface.second(); r.asked(); break;
            case 5: if (any (400) == 0) { r.project.shelf.put (0, std::make_unique<Content>()); r.surface.projectWasLoaded(); } break;
            default: r.pad (any (16), any (4)); break;
        }
        if (turn % 8 == 0)
        {
            const auto s = r.surface.screen();
            for (const auto& f : s.fields)
                fine = fine && f.name.size() <= 5 && f.value.size() <= 5;
            fine = fine && s.line.size() <= 21;
            for (int c = 0; c < 16; ++c)
                for (int row = 0; row < 4; ++row)
                    fine = fine && r.surface.padColour (c, row) <= 0xffffff;
            for (int k = 0; k < numKeys; ++k)
                fine = fine && ! r.surface.keyHint ((Key) k).empty() && (int) r.surface.keyLight ((Key) k) < 4;
            fine = fine && ! r.surface.knobHint (any (numKnobs)).empty();
            r.surface.padHint (any (16), any (4));
        }
    }
    check (fine, "40,000 random turns, and all of it fits the display");
}
} // namespace

int main()
{
    gates_();
    everyBarFromTheKeyboard();
    knobs_();
    shifts();
    keyboard();
    others();
    anything();
    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
