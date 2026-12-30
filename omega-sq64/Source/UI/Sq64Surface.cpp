#include "UI/Sq64Surface.h"

#include <Sequencer/Random.h>
#include <Sequencer/StepClock.h>

#include <cmath>
#include <cstdio>

namespace omega::sq64
{
namespace
{
const char* const noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
std::string noteName (int n) { return n < 0 ? "-" : noteNames[n % 12] + std::to_string (n / 12 - 1); }
std::string percent (int v) { return std::to_string (v) + "%"; }
std::string number (double v, int places) { char text[24]; std::snprintf (text, sizeof text, "%.*f", places, v); return text; }
std::string signedNumber (int v) { return (v > 0 ? "+" : "") + std::to_string (v); }

std::string gateName (int gate) { return gate <= gates::longest ? percent (gate) : gate == gates::tie ? "TIE" : "SL" + std::to_string (gates::slideOf (gate)); }
std::string playsName (int c)
{
    if (c <= when::always)
        return percent (c);
    const bool inverse = c >= when::firstNotRatio;
    const auto& r = when::ratios[(size_t) std::clamp (c - (inverse ? when::firstNotRatio : when::firstRatio), 0, when::numRatios - 1)];
    std::string text;
    for (int i = 1; i <= std::min (r.of, 5); ++i)
        text += (i == r.turn) != inverse ? 'x' : '-';
    return text;
}
std::string sliceName (int s) { return s == 0 ? "OFF" : std::to_string (slices::number (s)) + (slices::kind (s) == slices::flat ? "FLT" : slices::kind (s) == slices::down ? "DN" : "UP"); }
std::string wayName (int v, const char* a, const char* b) { return v != 0 ? b : a; }

// A cell by so much, kept within its limits.
template <typename T> void move (Cell<T>& cell, int by, int low, int high) { cell = (T) std::clamp ((int) cell.get() + by, low, high); }
int bits (std::uint64_t w) { int n = 0; for (; w != 0; w &= w - 1) ++n; return n; }
constexpr std::uint64_t bit (int i) { return std::uint64_t { 1 } << i; }
int firstOf (std::uint64_t w) { for (int i = 0; i < 64; ++i) if (w >> i & 1) return i; return 0; }
int lowestOf (std::uint64_t notes) { int n = 128; for (int i = 0; i < NoteSet::count (notes); ++i) n = std::min (n, NoteSet::at (notes, i)); return n; }
int highestOf (std::uint64_t notes) { int n = -1; for (int i = 0; i < NoteSet::count (notes); ++i) n = std::max (n, NoteSet::at (notes, i)); return n; }

enum { shiftReverse = 4, shiftBounce, shiftStoch, shiftRandom, shift32, shift16, shift8, shift4, shiftTriplets, shiftResync, shiftFree, shiftClear };
constexpr int controlKnobs = 64, controlTracks = controlKnobs + 16; // where their values are kept
} // namespace

Sq64Surface::Sq64Surface (Project& p, Device& d) : project (p), device (d) {}

// ---- Which pad is what

Sq64Surface::Spot Sq64Surface::spotOf (int column, int row) const
{
    if (zoom >= 0)
        return { lineOf (zoom), row * barSteps + column };
    return { lineOf (row), bar * barSteps + column };
}

int Sq64Surface::noteOfPad (int column, int row) const
{
    if (row < 1)
        return -1;
    const int base = 48 + octave * 12;
    int note = base + column;
    if (const auto layout = (Keyboard) project.globals.keyboard.get(); layout == Keyboard::iso)
        note += (3 - row) * 5;
    else if (layout == Keyboard::octaves)
        note += (3 - row) * 12;
    return note < 128 ? note : -1;
}

int Sq64Surface::drumOfPad (int column, int row, int& velocity) const
{
    velocity = 100;
    switch ((DrumPads) project.globals.drumPads.get())
    {
        case DrumPads::four:     return column < 4 ? row * 4 + column : -1;
        case DrumPads::fourUp:   return column < 4 ? (3 - row) * 4 + column : -1;
        case DrumPads::velocity: velocity = row == 1 ? 32 : row == 2 ? 80 : 127; return row > 0 ? column : -1;
        default:                 return row >= 2 && column < 8 ? (row - 2) * 8 + column : -1;
    }
}

int Sq64Surface::stepOfDrumPads (int column, int row) const
{
    const auto layout = (DrumPads) project.globals.drumPads.get();
    if (layout == DrumPads::four || layout == DrumPads::fourUp)
        return row < 2 && column >= 8 ? bar * barSteps + row * 8 + column - 8 : -1;
    return row == 0 ? topStep (column) : -1;
}

std::vector<std::pair<int, int>> Sq64Surface::ofTrack (int t, int which) const
{
    if (t != drumTrack)
        return { { t, which } };
    if (zoom == drumTrack)
        return { { lineOf (drumTrack), which } };
    std::vector<std::pair<int, int>> all;
    for (int d = 0; d < numDrums; ++d)
        all.push_back ({ numMelody + d, which });
    return all;
}

// ---- Keys

void Sq64Surface::show (View v)
{
    if (project.stepLine >= 0 && v != View::keyboard)
        project.stepLine = -1;
    view = v;
    heldSteps = 0;
    copyLine = -1;
    action = 0;
    asksColumn = -1;
    waitsForTrack = false;
    messageFor = 0;
}

void Sq64Surface::chooseTrack (int t)
{
    if (isHeld (keyPitch) || view == View::keyboard)
    {
        track = t;
        if (view != View::keyboard)
            show (View::keyboard);
        return;
    }
    heldSteps = 0;
    zoom = zoom == t ? -1 : t;
    track = t;
    globalDrum = -1;
    messageFor = 0;
}

void Sq64Surface::pressBar (int which)
{
    if (asksColumn >= 0)
    {
        const int column = asksColumn, row = asksRow;
        asksColumn = -1;
        if (which == 3)
        {
            say ("CANCELLED");
            return;
        }
        if (view == View::projects)
        {
            const int slot = row * columns + column;
            if (action == 1 && which == 0)
            {
                project.content().name = newName;
                device.saveProject (slot);
                say ("SAVED");
            }
            else if (action == 2)
            {
                if (which == 0 || which == 2)
                    device.clearProject (slot);
                if (which == 1 || which == 2)
                    device.clearProject (-1);
                say ("INITIALISED");
            }
        }
        else if (view == View::patterns && which == 0)
        {
            const auto to = ofTrack (row, column);
            if (action == 1)
            {
                remember (to);
                for (const auto& [l, p] : to)
                {
                    auto& patterns = project.content().patterns[(size_t) l];
                    if (patternOf (l) != p)
                        patterns[(size_t) p] = patterns[(size_t) patternOf (l)];
                    patterns[(size_t) p].name = newName;
                }
                say ("COPIED");
            }
            else
            {
                remember (to);
                for (const auto& [l, p] : to)
                    project.content().patterns[(size_t) l][(size_t) p] = Pattern();
                say ("CLEARED");
            }
            edited();
        }
        return;
    }
    if (view != View::control && view != View::keyboard && zoom >= 0) // all four bars are on the pads; the key says how long the pattern is
        return;
    bar = which;
}

void Sq64Surface::keyDown (Key k, bool held, double seconds)
{
    if (held && k != keyShift && k != keyTap)
    {
        heldKey = heldKey == k ? -1 : k;
        return;
    }
    if (k == keyShift)
    {
        if (heldSteps != 0 && view != View::keyboard) // Step Copy
        {
            copyLine = copyLine >= 0 ? -1 : heldLine;
            copySteps_ = heldSteps;
            return;
        }
        latchedShift = ! latchedShift;
        return;
    }
    if (k >= keyA && k <= keyD)
    {
        const int t = k - keyA;
        if (waitsForTrack)
        {
            beginStepRecording (t);
            return;
        }
        if (view == View::control)
        {
            pressControl (t, rows, true);
            return;
        }
        if (shift() && view != View::keyboard && view != View::chain)
        {
            const bool on = t == drumTrack ? ! device.isMuted (numMelody) : ! device.isMuted (t);
            for (int l = t; l < (t == drumTrack ? numLines : t + 1); ++l)
                device.setMuted (l, on);
            say (on ? "MUTED" : "UNMUTED");
            return;
        }
        chooseTrack (t);
        heldKey = -1;
        return;
    }
    if (k >= keyBar1 && k <= keyBar4)
    {
        pressBar (k - keyBar1);
        return;
    }
    const bool steps = project.stepLine >= 0;
    switch (k)
    {
        case keyTap:
        {
            if (! taps.empty() && seconds - taps.back() > 2.0)
                taps.clear();
            taps.push_back (seconds);
            if (taps.size() > 5)
                taps.erase (taps.begin());
            if (taps.size() >= 3 && ! device.followsSong())
                device.setTempo (std::clamp (60.0 * (double) (taps.size() - 1) / (taps.back() - taps.front()), 30.0, 300.0));
            break;
        }
        case keyRec:
            if (steps) // REST
            {
                auto& step = pattern (project.stepLine).steps[(size_t) (project.stepAt & (maxSteps - 1))];
                step.change ([] (Sound& s) { s.isOn = false; });
                const int next = project.stepAt + 1;
                if (next >= pattern (project.stepLine).numSteps())
                    project.stepLine = -1;
                else
                    project.stepAt = (std::uint8_t) next;
                edited();
            }
            else if (device.isRunning() || project.isRecording != 0)
                project.isRecording = project.isRecording != 0 ? 0 : 1;
            else if (waitsForTrack) // pressed again: it records once PLAY is pressed
            {
                waitsForTrack = false;
                project.isRecording = 1;
            }
            else
            {
                waitsForTrack = true;
                say ("STEP REC: PRESS A-D");
            }
            break;
        case keyStop:
            if (steps || waitsForTrack)
            {
                project.stepLine = -1;
                waitsForTrack = false;
            }
            else
            {
                project.isRecording = 0;
                device.stop();
            }
            break;
        case keyPlay:
            if (steps) // the next step, tied to the one before while a key is down
            {
                auto& p = pattern (project.stepLine);
                const int at = project.stepAt;
                if (playingNote >= 0 && at > 0)
                {
                    p.steps[(size_t) (at - 1)].change ([] (Sound& s) { s.gate = gates::tie; });
                    edited();
                }
                if (at + 1 >= p.numSteps())
                    project.stepLine = -1;
                else
                    project.stepAt = (std::uint8_t) (at + 1);
                break;
            }
            if (waitsForTrack)
            {
                waitsForTrack = false;
                project.isRecording = 1;
            }
            device.pressPlay();
            break;
        case keyControl:  show (View::control); break;
        case keyGate:     show (View::gate); break;
        case keyPitch:    // pressed again, it turns to the keyboard and back
            show (view == View::pitch ? View::keyboard : View::pitch);
            break;
        case keyMod:      show (View::mod); break;
        case keyLoop:     show (View::loop); break;
        case keyGlobal:
            if (view == View::global)
                globalPage = (globalPage + 1) % (int) globalPages().size();
            else
            {
                show (View::global);
                globalPage = 0;
            }
            break;
        case keyProjects: show (View::projects); break;
        case keyPatterns:
            if (shift())
            {
                show (View::chain);
                latchedShift = false;
            }
            else
                show (View::patterns);
            break;
        default: break;
    }
    heldKey = -1;
}

void Sq64Surface::keyUp (Key k)
{
    if (view == View::control && k >= keyA && k <= keyD)
        pressControl (k - keyA, rows, false);
}

// ---- Pads

void Sq64Surface::padDown (int column, int row, bool held)
{
    padUp();
    if (copyLine >= 0 && isStepView())
    {
        copySteps (spotOf (column, row));
        return;
    }
    if (heldKey == keyD && column < 4) // which of the drums is shown
    {
        drum = row * 4 + column;
        track = zoom = drumTrack;
        heldKey = -1;
        return;
    }
    if (shift() && view != View::keyboard && view != View::chain)
    {
        pressShifted (column, row);
        return;
    }
    switch (view)
    {
        case View::gate: case View::pitch: case View::mod: pressStep (column, row, held); break;
        case View::keyboard: pressKeyboard (column, row, held); break;
        case View::loop:     pressLoop (column, row); break;
        case View::control:  pressControl (column, row, true); break;
        case View::global:   pressGlobal (column, row); break;
        case View::projects: pressProject (row * columns + column); break;
        case View::patterns: pressPattern (column, row); break;
        case View::chain:    pressChain (column, row); break;
    }
}

void Sq64Surface::padDrag (int column, int row)
{
    if (view == View::gate && paints)
    {
        const auto at = spotOf (column, row);
        auto& step = pattern (at.line).steps[(size_t) at.step];
        if (step.isOn() != paintsOn)
        {
            step.change ([this] (Sound& s) { s.isOn = paintsOn; });
            if (paintsOn && at.line < numMelody && step.notes == 0)
                step.notes = NoteSet::only (lastNote);
            edited();
        }
    }
    else if (view == View::keyboard && playingNote >= 0)
    {
        if (track == drumTrack)
        {
            int velocity = 100;
            if (const int d = drumOfPad (column, row, velocity); d >= 0 && numMelody + d != playingLine)
            {
                endNote();
                drum = d;
                playNote (numMelody + d, project.globals.drums[(size_t) d].note, velocity);
            }
        }
        else if (const int note = noteOfPad (column, row); note >= 0 && note != playingNote)
        {
            endNote();
            playNote (track, note, 100);
        }
    }
    else if (view == View::loop && loopType == 0 && loopLine >= 0)
        if (const auto at = spotOf (column, row); at.line == loopLine)
        {
            const int a = std::min (loopFirst, at.step), b = std::max (loopFirst, at.step);
            std::uint64_t steps = 0;
            for (int i = a; i <= b; ++i)
                steps |= bit (i);
            project.loops[(size_t) loopLine].steps = steps;
            loopLast = at.step == loopFirst ? loopLast : at.step;
        }
}

void Sq64Surface::padUp()
{
    paints = false;
    endNote();
    if (controlPadDown >= 0)
        pressControl (controlPadDown % columns, controlPadDown / columns, false);
}

void Sq64Surface::pressStep (int column, int row, bool held)
{
    const auto at = spotOf (column, row);
    track = trackOf (at.line);
    auto& p = pattern (at.line);
    auto& step = p.steps[(size_t) at.step];
    if (at.step >= p.numSteps()) // beyond its end
    {
        say ("PATTERN IS " + std::to_string (p.numSteps()) + " STEPS");
        return;
    }
    if (view == View::gate && ! held)
    {
        if (isHeld (keyGate)) // TIE ON
        {
            step.change ([] (Sound& s) { s.isOn = true; s.gate = gates::isTied (s.gate) ? 50 : (int) gates::tie; });
            if (at.line < numMelody && step.notes == 0)
                step.notes = NoteSet::only (lastNote);
            edited();
            return;
        }
        heldSteps = 0;
        paints = true;
        paintsOn = ! step.isOn();
        step.change ([this] (Sound& s) { s.isOn = paintsOn; });
        if (paintsOn && at.line < numMelody && step.notes == 0)
            step.notes = NoteSet::only (lastNote);
        edited();
        return;
    }
    // The steps the knobs change: one, or several with the right button.
    const bool was = heldLine == at.line && (heldSteps & bit (at.step)) != 0;
    if (! held || heldLine != at.line)
        heldSteps = 0;
    heldLine = at.line;
    heldSteps = was ? heldSteps & ~bit (at.step) : heldSteps | bit (at.step);
    noteIn = 0;
}

void Sq64Surface::copySteps (Spot to)
{
    const bool same = copyLine < numMelody && to.line < numMelody, drums = copyLine >= numMelody && to.line >= numMelody;
    if (! same && ! drums)
        say ("NOT FROM A-C TO D");
    else
    {
        // From the first held to the last, all of them.
        const int first = firstOf (copySteps_);
        int last = first;
        for (int i = first; i < maxSteps; ++i)
            if (copySteps_ & bit (i))
                last = i;
        const auto from = pattern (copyLine).steps;
        auto& p = pattern (to.line);
        for (int i = first; i <= last && to.step + i - first < maxSteps; ++i)
            p.steps[(size_t) (to.step + i - first)] = from[(size_t) i];
        say ("STEP COPIED");
        edited();
    }
    copyLine = -1;
    heldSteps = 0;
}

void Sq64Surface::playNote (int l, int note, int velocity)
{
    playingLine = l;
    playingNote = note;
    project.actions.push ({ Action::noteOn, (std::uint8_t) l, (std::uint8_t) note, (std::uint8_t) velocity });
    say (l < numMelody ? noteName (note) : "DRUM " + std::to_string (l - numMelody + 1));
}
void Sq64Surface::endNote()
{
    if (playingNote >= 0)
        project.actions.push ({ Action::noteOff, (std::uint8_t) playingLine, (std::uint8_t) playingNote });
    playingNote = -1;
}

void Sq64Surface::toggleNote (int note)
{
    auto& p = pattern (heldLine);
    for (int i = 0; i < maxSteps; ++i)
    {
        if (! (heldSteps & bit (i)))
            continue;
        auto& step = p.steps[(size_t) i];
        const auto notes = step.getNotes();
        step.notes = NoteSet::has (notes, note) ? NoteSet::without (notes, note) : NoteSet::with (notes, note, mostNotes);
        if (setsGate)
            step.change ([&step] (Sound& s) { s.isOn = step.notes != 0; });
    }
    lastNote = note;
    edited();
}

void Sq64Surface::pressKeyboard (int column, int row, bool held)
{
    const bool byStep = project.stepLine >= 0;
    if (track == drumTrack)
    {
        int velocity = 100;
        const int d = drumOfPad (column, row, velocity), at = stepOfDrumPads (column, row);
        if (d >= 0)
        {
            if (heldSteps != 0 && ! byStep) // that drum on the steps held
            {
                auto& p = pattern (numMelody + d);
                for (int i = 0; i < maxSteps; ++i)
                    if (heldSteps & bit (i))
                        p.steps[(size_t) i].change ([velocity] (Sound& s) { s.isOn = ! s.isOn; s.mod = velocity * 2; });
                drum = d;
                heldLine = numMelody + d;
                edited();
                return;
            }
            if (! byStep)
                drum = d;
            playNote (byStep ? project.stepLine.get() : numMelody + d, project.globals.drums[(size_t) d].note, velocity);
        }
        else if (at >= 0 && byStep)
            project.stepAt = (std::uint8_t) std::min (at, pattern (project.stepLine).numSteps() - 1);
        else if (at >= 0)
        {
            if (! held)
                heldSteps &= bit (at);
            heldLine = line();
            heldSteps ^= bit (at);
        }
        return;
    }
    if (row == 0)
    {
        const int at = topStep (column);
        if (byStep)
        {
            project.stepAt = (std::uint8_t) std::min (at, pattern().numSteps() - 1);
            return;
        }
        if (! held || heldLine != line())
            heldSteps = heldLine == line() ? heldSteps & bit (at) : 0;
        heldLine = line();
        heldSteps ^= bit (at);
        noteIn = 0;
        return;
    }
    const int note = noteOfPad (column, row);
    if (note < 0)
        return;
    if (heldSteps != 0 && ! byStep)
    {
        toggleNote (pattern().scaleOnRoot().snapped (note));
        return;
    }
    lastNote = pattern().scaleOnRoot().snapped (note);
    playNote (track, note, 100);
}

void Sq64Surface::beginStepRecording (int t)
{
    show (View::keyboard);
    track = t;
    bar = 0;
    project.stepAt = 0;
    project.stepLine = (std::int8_t) line();
    say ("STEP REC: PLAY NOTES");
}

// The functions printed under the pads: a row for each track.
void Sq64Surface::pressShifted (int column, int row)
{
    if (column < 4)
    {
        const int l = numMelody + row * 4 + column;
        device.setMuted (l, ! device.isMuted (l));
        say ("DRUM " + std::to_string (l - numMelody + 1) + (device.isMuted (l) ? " MUTED" : " UNMUTED"));
        return;
    }
    const int l = lineOf (row);
    auto& p = pattern (l);
    const auto order = [&] (Order o)
    {
        p.order = (std::uint8_t) (p.getOrder() == o ? Order::plain : o);
        if (o == Order::stochastic && p.getOrder() == o) // other odds each time
            for (size_t i = 0; i < p.odds.size(); ++i)
                p.odds[i] = (std::uint8_t) (1 + (int) (luck (oddsMade++, l, 30) * 9.0f));
        say (o == Order::bounce ? "BOUNCE" : o == Order::stochastic ? "STOCHASTIC" : "RANDOM");
        message += p.getOrder() == o ? " ON" : " OFF";
    };
    track = row;
    switch (column)
    {
        case shiftReverse:    p.isReversed = p.isReversed != 0 ? 0 : 1; say (p.isReversed != 0 ? "REVERSE ON" : "REVERSE OFF"); break;
        case shiftBounce:     order (Order::bounce); break;
        case shiftStoch:      order (Order::stochastic); break;
        case shiftRandom:     order (Order::random); break;
        case shift32: case shift16: case shift8: case shift4:
            p.division = (std::uint8_t) ((column - shift32) * 2 + 2 - (isTriplet (p.division) ? 1 : 0));
            say (std::string ("DIVISION ") + divisions[p.division].name);
            break;
        case shiftTriplets:
            if (isTriplet (p.division))       p.division = (std::uint8_t) (p.division + 1);
            else if (hasTriplet (p.division)) p.division = (std::uint8_t) (p.division - 1);
            say (std::string ("DIVISION ") + divisions[p.division].name);
            break;
        case shiftResync:     project.actions.push ({ Action::resync, (std::uint8_t) l }); say ("RESYNC"); return;
        case shiftFree:       p.isFree = p.isFree != 0 ? 0 : 1; say (p.isFree != 0 ? "POLYRHYTHM ON" : "POLYRHYTHM OFF"); break;
        default:              clearLine (l); break;
    }
    edited();
}

void Sq64Surface::remember (std::vector<std::pair<int, int>> which)
{
    cleared.were.clear();
    for (const auto& [l, p] : which)
        cleared.were.push_back (std::make_unique<Pattern> (project.content().patterns[(size_t) l][(size_t) p]));
    cleared.which = std::move (which);
}

void Sq64Surface::takeBack()
{
    for (size_t i = 0; i < cleared.which.size(); ++i)
        project.content().patterns[(size_t) cleared.which[i].first][(size_t) cleared.which[i].second] = *cleared.were[i];
    cleared = {};
    edited();
}

// Its steps go, its settings stay. Pressed again before anything has changed, they come back.
void Sq64Surface::clearLine (int l)
{
    auto& p = pattern (l);
    const std::vector<std::pair<int, int>> which { { l, patternOf (l) } };
    const bool isEmpty = std::all_of (p.steps.begin(), p.steps.end(), [] (const Step& s) { return s.isPlain(); });
    if (isEmpty && cleared.which == which)
    {
        takeBack();
        say ("CLEAR UNDONE");
        return;
    }
    remember (which);
    for (auto& s : p.steps)
        s = Step();
    say ("CLEARED: AGAIN UNDOES");
}

void Sq64Surface::pressLoop (int column, int row)
{
    const auto at = spotOf (column, row);
    auto& loop = project.loops[(size_t) at.line];
    track = trackOf (at.line);
    if (at.step >= pattern (at.line).numSteps())
        return;
    if (loopType == 1) // SELECT
    {
        loop.steps = loop.steps ^ bit (at.step);
        return;
    }
    // RANGE: the first step, then the last; the same one twice lets go.
    if (loop.steps != 0 && loopLine == at.line && (at.step == loopLast || (at.step == loopFirst && loopLast < 0)))
    {
        loop.steps = 0;
        loopFirst = loopLast = -1;
        return;
    }
    if (loop.steps == 0 || loopLine != at.line || loopLast >= 0)
    {
        loop.steps = bit (at.step);
        loopFirst = at.step;
        loopLast = -1;
        loopLine = at.line;
        return;
    }
    std::uint64_t steps = 0;
    for (int i = std::min (loopFirst, at.step); i <= std::max (loopFirst, at.step); ++i)
        steps |= bit (i);
    loop.steps = steps;
    loopLast = at.step;
}

void Sq64Surface::pressPattern (int column, int row)
{
    track = row;
    const auto which = ofTrack (row, column);
    if (isHeld (keyPatterns))
    {
        std::string name;
        for (int i = 0; i < Name::size; ++i)
            name += Name::letter (project.content().patterns[(size_t) which[0].first][(size_t) column].name, i);
        say ("PTN " + std::to_string (column + 1) + " " + name);
        return;
    }
    if (action == 2 && cleared.which == which && std::all_of (which.begin(), which.end(), [this] (const auto& w) { return project.content().patterns[(size_t) w.first][(size_t) w.second].isPlain(); }))
    {
        takeBack();
        say ("CLEAR UNDONE");
        return;
    }
    if (action != 0)
    {
        asksColumn = column;
        asksRow = row;
        if (action == 1)
            newName = pattern (which[0].first).name;
        letterAt = 0;
        return;
    }
    project.content().isChained[(size_t) row] = 0;
    for (const auto& [l, p] : which)
        project.actions.push ({ Action::playPattern, (std::uint8_t) l, (std::uint8_t) p });
    edited();
}

void Sq64Surface::pressChain (int column, int row)
{
    auto& c = project.content();
    if (asksRow >= 0 && asksColumn >= 0) // EDIT: the row now shows the patterns to choose from
    {
        const int t = asksRow, slot = asksColumn;
        asksColumn = -1;
        if (row != t)
            return;
        auto& chain = c.chains[(size_t) t];
        const int length = c.lengthOf (t);
        if (isHeld (keyPatterns) && slot < length && length < chainLength) // Chain insert
            for (int i = length; i > slot; --i)
                chain[(size_t) i] = chain[(size_t) (i - 1)].get();
        chain[(size_t) std::min (slot, length)] = (std::uint8_t) (column + 1);
        c.isChained[(size_t) t] = 1;
        heldKey = -1;
        edited();
        return;
    }
    track = row;
    if (action == 1)
    {
        asksColumn = column;
        asksRow = row;
        return;
    }
    if (column >= c.lengthOf (row))
        return;
    if (action == 2)
    {
        auto& chain = c.chains[(size_t) row];
        for (int i = column; i < chainLength; ++i)
            chain[(size_t) i] = i + 1 < chainLength ? chain[(size_t) (i + 1)].get() : std::uint8_t { 0 };
        if (c.lengthOf (row) == 0)
            c.isChained[(size_t) row] = 0;
        edited();
        return;
    }
    if (isHeld (keyPatterns))
    {
        say ("SLOT " + std::to_string (column + 1) + ": PTN " + std::to_string (c.chains[(size_t) row][(size_t) column]));
        return;
    }
    if (c.isChained[(size_t) row] == 0)
        c.isChained[(size_t) row] = 1;
    else
        project.actions.push ({ Action::playSlot, (std::uint8_t) row, (std::uint8_t) column });
}

void Sq64Surface::pressProject (int slot)
{
    if (isHeld (keyProjects))
    {
        say (std::to_string (slot + 1) + " " + (device.hasProject (slot) ? device.projectName (slot) : "EMPTY"));
        return;
    }
    if (action == 0)
    {
        if (device.hasProject (slot))
            device.loadProject (slot);
        else
            say ("PROJECT " + std::to_string (slot + 1) + " IS EMPTY");
        return;
    }
    asksColumn = slot % columns;
    asksRow = slot / columns;
    newName = project.content().name;
    letterAt = 0;
}

// The pads as controls for something else. The sixteen maps are four kinds, each from four places on.
void Sq64Surface::pressControl (int column, int row, bool on)
{
    const auto& g = project.globals;
    const int map = g.controlMap, kind = map % 4, from = map / 4;
    const auto channel = (std::uint8_t) (g.controlChannel & 15);
    if (row == rows)
    {
        if (! on)
            return;
        auto& v = controls[(size_t) (controlTracks + column)];
        v = v != 0 ? 0 : 127;
        project.actions.push ({ Action::control, channel, (std::uint8_t) (80 + column), v });
        return;
    }
    const int pad = row * columns + column, number = ((rows - 1 - row) * columns + column + from * 16) & 127;
    controlPadDown = on ? pad : -1;
    auto& v = controls[(size_t) pad];
    if (kind == 2) // stays
    {
        if (! on)
            return;
        v = v != 0 ? 0 : 127;
    }
    else
        v = on ? 127 : 0;
    if (kind == 0) // notes
        project.actions.push ({ Action::controlNote, channel, (std::uint8_t) std::min (127, number + 36), (std::uint8_t) (on ? 100 : 0) });
    else
        project.actions.push ({ Action::control, channel, (std::uint8_t) (kind == 3 ? 64 + column : number), kind == 3 ? (std::uint8_t) (on ? (rows - row) * 127 / rows : 0) : v });
}

void Sq64Surface::pressGlobal (int column, int row)
{
    if (zoom == drumTrack && column < 4)
    {
        const int d = row * 4 + column;
        globalDrum = globalDrum == d ? -1 : d;
        globalPage = 0;
        return;
    }
    if (isHeld (keyControl) && column >= 12) // which map the pads are
    {
        project.globals.controlMap = (std::uint8_t) (row * 4 + column - 12);
        say ("CONTROL MAP " + std::to_string (project.globals.controlMap + 1));
        return;
    }
    const auto pages = globalPages();
    for (size_t i = 0; i < pages.size(); ++i)
        if (pages[i].column == column && pages[i].row == row)
            globalPage = (int) i;
}

// ---- Knobs

template <typename F> void Sq64Surface::changeHeld (F&& f)
{
    auto& p = pattern (heldLine);
    for (int i = 0; i < maxSteps; ++i)
        if (heldSteps & bit (i))
            p.steps[(size_t) i].change (f);
}

std::vector<Sq64Surface::Knob> Sq64Surface::gateKnobs() const
{
    auto* self = const_cast<Sq64Surface*> (this);
    auto& p = pattern();
    if (heldSteps != 0)
    {
        const auto s = pattern (heldLine).steps[(size_t) firstOf (heldSteps)].getSound();
        return {
            { "LEN", gateName (s.gate), [self] (int by) { self->changeHeld ([by] (Sound& x) { x.gate = std::clamp (x.gate + by, 0, (int) gates::longestSlide); }); } },
            { "OFFS", percent (s.offset), [self] (int by) { self->changeHeld ([by] (Sound& x) { x.offset = std::clamp (x.offset + by, -50, 49); }); } },
            { "PLAY", playsName (s.plays), [self] (int by)
              {
                  self->changeHeld ([by] (Sound& x)
                  {
                      int at = (int) (std::find (playsWhen.begin(), playsWhen.end(), (std::uint8_t) x.plays) - playsWhen.begin());
                      at = std::clamp (std::min (at, (int) playsWhen.size() - 1) + by, 0, (int) playsWhen.size() - 1);
                      x.plays = playsWhen[(size_t) at];
                  });
              } },
            { "SLICE", sliceName (s.slice), [self] (int by) { self->changeHeld ([by] (Sound& x) { x.slice = std::clamp (x.slice + by, 0, slices::count - 1); }); } },
        };
    }
    const auto rotate = [&p] (int by)
    {
        const auto was = p.steps;
        const int n = p.numSteps();
        for (int i = 0; i < n; ++i)
            p.steps[(size_t) (((i + by) % n + n) % n)] = was[(size_t) i];
    };
    if (shift())
        return {
            { "STEPS", std::to_string (p.numSteps()), [&p] (int by) { p.length = (std::uint8_t) std::clamp ((p.numSteps() + (by > 0 ? 0 : 3)) / 4 * 4 + by * 4, 4, maxSteps); } },
            { "ROTAT", "BEAT", [rotate] (int by) { rotate (by * 4); } },
        };
    return {
        { "STEPS", std::to_string (p.numSteps()), [&p] (int by) { move (p.length, by, 1, maxSteps); } },
        { "ROTAT", "< >", rotate },
        { "FILL", percent (p.fill), [&p] (int by) { move (p.fill, by, 0, 100); } },
        { "SLIDE", (Shape) p.slide.get() == Shape::linear ? "LIN" : shapeNames[std::min<int> (p.slide, 2)], [&p] (int by) { move (p.slide, by, 0, (int) Shape::count - 1); } },
    };
}

std::vector<Sq64Surface::Knob> Sq64Surface::pitchKnobs() const
{
    auto* self = const_cast<Sq64Surface*> (this);
    if (line() >= numMelody)
        return view == View::keyboard ? gateKnobs() : std::vector<Knob> { { "ONLY", "A-C", [] (int) {} } };
    auto& p = pattern();
    const auto moveAll = [&p] (int by)
    {
        for (auto& s : p.steps)
            if (const auto notes = s.getNotes(); notes != 0 && lowestOf (notes) + by >= 0 && highestOf (notes) + by < 128)
                s.notes = NoteSet::each (notes, [by] (int n) { return n + by; });
    };
    if (heldSteps != 0)
    {
        auto& step = pattern (heldLine).steps[(size_t) firstOf (heldSteps)];
        const auto notes = step.getNotes();
        const int count = NoteSet::count (notes), chosen = noteIn < count ? NoteSet::at (notes, noteIn) : -1;
        const auto each = [self] (auto&& f) // on every step held
        {
            for (int i = 0; i < maxSteps; ++i)
                if (self->heldSteps & bit (i))
                    f (self->pattern (self->heldLine).steps[(size_t) i]);
        };
        return {
            { "NOTE", noteName (chosen), [self, each] (int by)
              {
                  each ([self, by] (Step& s)
                  {
                      const auto was = s.getNotes();
                      const int n = self->noteIn < NoteSet::count (was) ? NoteSet::at (was, self->noteIn) : -1;
                      if (n < 0 && by < 0)
                          return;
                      int next = n < 0 ? self->lastNote : n + by;
                      while (n < 0 && next < 127 && NoteSet::has (was, next))
                          ++next; // one that is not there yet
                      // Turned down past the lowest, the note goes; where there is none, it adds one.
                      std::uint64_t fresh = 0;
                      for (int i = 0; i < NoteSet::count (was); ++i)
                          if (const int own = i == self->noteIn ? next : NoteSet::at (was, i); own >= 0 && ! NoteSet::has (fresh, own))
                              fresh = NoteSet::with (fresh, std::min (own, 127), mostNotes);
                      if (n < 0 && ! NoteSet::has (fresh, next))
                          fresh = NoteSet::with (fresh, next, mostNotes);
                      s.notes = fresh;
                      if (next >= 0)
                          self->lastNote = std::min (next, 127);
                      if (self->setsGate && fresh != 0 && was == 0)
                          s.change ([] (Sound& x) { x.isOn = true; });
                  });
              } },
            { "SEL", std::to_string (noteIn + 1) + "/" + std::to_string (count), [self, count] (int by) { self->noteIn = std::clamp (self->noteIn + by, 0, std::min (count, mostNotes - 1)); } },
            { "TRANS", "< >", [each] (int by)
              {
                  each ([by] (Step& s)
                  {
                      if (const auto n = s.getNotes(); n != 0 && lowestOf (n) + by >= 0 && highestOf (n) + by < 128)
                          s.notes = NoteSet::each (n, [by] (int x) { return x + by; });
                  });
              } },
            { "INV", "< >", [each] (int by)
              {
                  each ([by] (Step& s)
                  {
                      auto n = s.getNotes();
                      for (int i = 0; i < std::abs (by) && NoteSet::count (n) > 1; ++i)
                      {
                          const int moved = by > 0 ? lowestOf (n) : highestOf (n), to = moved + (by > 0 ? 12 : -12);
                          if (to < 0 || to > 127 || NoteSet::has (n, to))
                              break;
                          n = NoteSet::with (NoteSet::without (n, moved), to, mostNotes);
                      }
                      s.notes = n;
                  });
              } },
        };
    }
    if (shift())
        return {
            { "OCT", "< >", [moveAll] (int by) { moveAll (by * 12); } },
            { "ARP", std::to_string ((int) p.arpRate) + "x", [&p] (int by) { move (p.arpRate, by, 1, 4); } },
            { "ROOT", noteNames[p.root % 12], [&p] (int by) { move (p.root, by, 0, 11); } },
            { "KEYS", signedNumber (octave), [self] (int by) { self->octave = std::clamp (self->octave + by, -2, 2); } },
        };
    return {
        { "TRANS", "< >", moveAll },
        { "MODE", voicingNames[std::min<int> (p.voicing, 2)], [&p] (int by) { move (p.voicing, by, 0, (int) Voicing::count - 1); } },
        { "SCALE", std::string (scales[std::min<size_t> (p.scale, numScales - 1)].name).substr (0, 5), [&p] (int by) { move (p.scale, by, 0, numScales - 1); } },
        { "GATE", setsGate ? "ON" : "OFF", [self] (int by) { self->setsGate = by > 0; } },
    };
}

std::vector<Sq64Surface::Knob> Sq64Surface::modKnobs() const
{
    auto* self = const_cast<Sq64Surface*> (this);
    auto& p = pattern();
    const auto value = [] (int v) { return number (v * 0.5, v & 1 ? 1 : 0); };
    if (heldSteps != 0)
    {
        const auto s = pattern (heldLine).steps[(size_t) firstOf (heldSteps)].getSound();
        const int size = shift() ? 20 : 1;
        return {
            { "VALUE", value (s.mod), [self, size] (int by) { self->changeHeld ([by, size] (Sound& x) { x.mod = std::clamp (x.mod + by * size, 0, Sound::modUnits); }); } },
            {},
            { "RPROB", percent (s.modLuck), [self] (int by) { self->changeHeld ([by] (Sound& x) { x.modLuck = std::clamp (x.modLuck + by, 0, 100); }); } },
            { "RANGE", percent (s.modRange), [self] (int by) { self->changeHeld ([by] (Sound& x) { x.modRange = std::clamp (x.modRange + by, 0, 100); }); } },
        };
    }
    const auto first = p.steps[0].getSound();
    const auto all = [&p] (auto f) { for (auto& s : p.steps) s.change (f); };
    const auto rotate = [&p] (int by)
    {
        std::array<Sound, maxSteps> was;
        for (size_t i = 0; i < maxSteps; ++i)
            was[i] = p.steps[i].getSound();
        const int n = p.numSteps();
        for (int i = 0; i < n; ++i)
            p.steps[(size_t) (((i + by) % n + n) % n)].change ([&] (Sound& s) { s.mod = was[(size_t) i].mod; s.modLuck = was[(size_t) i].modLuck; s.modRange = was[(size_t) i].modRange; });
    };
    if (shift())
        return {
            { "ALL", "+-10", [all] (int by) { all ([by] (Sound& s) { s.mod = std::clamp (s.mod + by * 20, 0, Sound::modUnits); }); } },
            { "ROTAT", "BEAT", [rotate] (int by) { rotate (by * 4); } },
            { "RANGE", percent (first.modRange), [all, to = first.modRange] (int by) { all ([v = std::clamp (to + by, 0, 100)] (Sound& s) { s.modRange = v; }); } },
            { "MIDI", p.modGoes == byVelocity ? "VELO" : "CC" + std::to_string (p.modGoes - 1), [&p] (int by) { move (p.modGoes, by, 0, 128); } },
        };
    return {
        { "ALL", "+-0.5", [all] (int by) { all ([by] (Sound& s) { s.mod = std::clamp (s.mod + by, 0, Sound::modUnits); }); } },
        { "ROTAT", "< >", rotate },
        { "RPROB", percent (first.modLuck), [all, to = first.modLuck] (int by) { all ([v = std::clamp (to + by, 0, 100)] (Sound& s) { s.modLuck = v; }); } },
        { "SHAPE", (ModShape) p.modShape.get() == ModShape::linear ? "LIN" : modShapeNames[std::min<int> (p.modShape, 2)], [&p] (int by) { move (p.modShape, by, 0, (int) ModShape::count - 1); } },
    };
}

std::vector<Sq64Surface::GlobalPage> Sq64Surface::globalPages() const
{
    auto& g = project.globals;
    const auto channel = [] (Cell<std::uint8_t>& c) { return Knob { "CHAN", "CH" + std::to_string (c + 1), [&c] (int by) { move (c, by, 0, 15); } }; };
    const auto way = [] (const char* name, Cell<std::uint8_t>& c, const char* a, const char* b) { return Knob { name, wayName (c, a, b), [&c] (int by) { c = by > 0 ? 1 : 0; } }; };
    const auto note = [] (const char* name, Cell<std::uint8_t>& c) { return Knob { name, noteName (c), [&c] (int by) { move (c, by, 0, 127); } }; };
    const auto bias = [] (Cell<std::int8_t>& c) { return Knob { "BIAS", number (c * 0.01, 2), [&c] (int by) { move (c, by, -100, 100); } }; };
    if (zoom >= 0 && zoom < drumTrack)
    {
        auto& m = g.melody[(size_t) zoom];
        return {
            { 4, 0, "GATE CV", { way ("POL", m.gateFalls, "V-TRG", "S-TRG"), way ("VOLTS", m.gateIsTen, "5V", "10V") } },
            { 5, 0, "PITCH CV", { { "MODE", std::string (pitchModeNames[std::min<int> (m.pitchMode, 4)]).substr (0, 5), [&m] (int by) { move (m.pitchMode, by, 0, (int) PitchMode::count - 1); } }, bias (m.pitchBias), note ("0V", m.zeroNote) } },
            { 6, 0, "MOD CV", { { "RANGE", number (m.modVolts * 0.1, 1) + "V", [&m] (int by) { move (m.modVolts, by, 0, 100); } }, bias (m.modBias) } },
            { 8, 0, "MIDI RX", { channel (m.receives) } },
            { 9, 0, "MIDI TX", { channel (m.sends) } },
        };
    }
    if (zoom == drumTrack && globalDrum >= 0)
    {
        auto& d = g.drums[(size_t) globalDrum];
        return {
            { 4, 0, "GATE CV", { way ("POL", d.gateFalls, "V-TRG", "S-TRG") } },
            { 8, 0, "MIDI RX", { channel (d.receives), { "NOTE", d.hears == 0 ? "AS TX" : noteName (d.hears - 1), [&d] (int by) { move (d.hears, by, 0, 128); } } } },
            { 9, 0, "MIDI TX", { channel (d.sends), note ("NOTE", d.note) } },
        };
    }
    if (zoom == drumTrack)
    {
        const auto everyDrum = [&g] (const char* name, Cell<std::uint8_t> Globals::Drum::* what, const char* a, const char* b)
        {
            const bool same = std::all_of (g.drums.begin(), g.drums.end(), [&] (const auto& d) { return d.*what == g.drums[0].*what; });
            const auto now = [&] { return a != nullptr ? wayName (g.drums[0].*what, a, b) : "CH" + std::to_string (g.drums[0].*what + 1); };
            return Knob { name, same ? now() : "---", [&g, what, a] (int by)
            {
                const int to = a != nullptr ? (by > 0 ? 1 : 0) : std::clamp ((g.drums[0].*what) + by, 0, 15);
                for (auto& d : g.drums)
                    d.*what = (std::uint8_t) to;
            } };
        };
        return {
            { 4, 0, "GATE CV", { everyDrum ("POL", &Globals::Drum::gateFalls, "V-TRG", "S-TRG"), way ("VOLTS", g.drumGateIsTen, "5V", "10V") } },
            { 8, 0, "MIDI RX", { everyDrum ("CHAN", &Globals::Drum::receives, nullptr, nullptr) } },
            { 9, 0, "MIDI TX", { everyDrum ("CHAN", &Globals::Drum::sends, nullptr, nullptr) } },
        };
    }
    static const char* const sources[] = { "INT", "USB", "MIDI", "SYNC" };
    const auto rate = [] (Cell<std::uint8_t>& c, int low) { return Knob { "PPQN", std::to_string (syncRates[std::min<size_t> (c, syncRates.size() - 1)]), [&c, low] (int by) { move (c, by, low, (int) syncRates.size() - 1); } }; };
    return {
        { 4, 0, "CLOCK SOURCE", { { "SRC", sources[std::clamp (device.syncSource(), 0, 3)], [this] (int by) { device.setSyncSource (std::clamp (device.syncSource() + by, 0, 3)); } } } },
        { 5, 0, "SYNC IN MODE", { rate (g.syncIn, 1), way ("POL", g.syncInFalls, "HIGH", "LOW") } },
        { 6, 0, "SYNC OUT MODE", { rate (g.syncOut, 0), way ("POL", g.syncOutFalls, "HIGH", "LOW") } },
        { 8, 0, "PROG. CHANGE RX", { { "CHAN", g.programFrom == 0 ? "ANY" : g.programFrom == 17 ? "OFF" : "CH" + std::to_string ((int) g.programFrom), [&g] (int by) { move (g.programFrom, by, 0, 17); } } } },
        { 9, 0, "PROG. CHANGE TX", { { "CHAN", g.sendsProgram == 0 ? "OFF" : "CH" + std::to_string ((int) g.sendsProgram), [&g] (int by) { move (g.sendsProgram, by, 0, 16); } } } },
        { 11, 0, "MOD DISPLAY / REC", { { "QUANT", std::array { "NONE", "1/8", "1/4", "1/2", "1/1" }[std::min<size_t> (g.recordTo, 4)], [&g] (int by) { move (g.recordTo, by, 0, (int) recordTo.size() - 1); } }, way ("MOD", g.showsValues, "GATES", "VALUE") } },
        { 12, 0, "KEYBOARD", { { "KEYS", std::string (keyboardNames[std::min<int> (g.keyboard, 2)]).substr (0, 5), [&g] (int by) { move (g.keyboard, by, 0, (int) Keyboard::count - 1); } },
                               { "DO", std::array { "TRANS", "ODUB", "OWRIT" }[std::min<size_t> (g.keysDo, 2)], [&g] (int by) { move (g.keysDo, by, 0, (int) KeysDo::count - 1); } } } },
        { 12, 1, "DRUMPAD", { { "PADS", std::array { "4x4-A", "4x4-B", "16+V", "8x2" }[std::min<size_t> (g.drumPads, 3)], [&g] (int by) { move (g.drumPads, by, 0, (int) DrumPads::count - 1); } } } },
        { 9, 2, "CONTROL MODE", { channel (g.controlChannel), { "MAP", std::to_string (g.controlMap + 1), [&g] (int by) { move (g.controlMap, by, 0, 15); } } } },
    };
}

std::vector<Sq64Surface::Knob> Sq64Surface::knobs() const
{
    auto* self = const_cast<Sq64Surface*> (this);
    const auto naming = [self] (std::vector<Knob> k)
    {
        k.push_back ({ "POS", std::to_string (self->letterAt + 1), [self] (int by) { self->letterAt = std::clamp (self->letterAt + by, 0, Name::size - 1); } });
        k.push_back ({ "CHAR", std::string (1, Name::letter (self->newName, self->letterAt)), [self] (int by)
        {
            static const std::string letters = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
            const auto at = letters.find (Name::letter (self->newName, self->letterAt));
            const int next = std::clamp ((at == std::string::npos ? 0 : (int) at) + by, 0, (int) letters.size() - 1);
            self->newName = Name::with (self->newName, self->letterAt, letters[(size_t) next]);
        } });
        return k;
    };
    const auto acts = [self] (std::array<const char*, 3> names) { return Knob { "ACT", names[(size_t) self->action], [self] (int by) { self->action = std::clamp (self->action + by, 0, 2); self->asksColumn = -1; } }; };
    static const std::array launches { "END", "BAR", "BEAT", "NOW" };
    switch (view)
    {
        case View::gate:     return gateKnobs();
        case View::pitch: case View::keyboard: return pitchKnobs();
        case View::mod:      return modKnobs();
        case View::loop:
        {
            auto& loop = project.loops[(size_t) line()];
            return {
                { "TEMPO", loopRates::all[std::min<size_t> (loop.rate, loopRates::all.size() - 1)].name, [&loop] (int by) { move (loop.rate, by, 0, (int) loopRates::all.size() - 1); } },
                { "RAND", percent (loop.luck), [&loop] (int by) { move (loop.luck, by, 0, 100); } },
                { "TYPE", loopType == 0 ? "RANGE" : "SEL", [self] (int by) { self->loopType = by > 0 ? 1 : 0; } },
                { "BACK", loop.goesOnFromThere != 0 ? "FREE" : "PHASE", [&loop] (int by) { loop.goesOnFromThere = by > 0 ? 1 : 0; } },
            };
        }
        case View::control:
        {
            std::vector<Knob> all;
            for (int i = 0; i < 4; ++i)
            {
                const int which = bar * 4 + i;
                all.push_back ({ "CC" + std::to_string (16 + which), std::to_string (controlValue (controlKnobs + which % 16)), [self, which] (int by)
                {
                    auto& v = self->controls[(size_t) (controlKnobs + which)];
                    v = (std::uint8_t) std::clamp (v + by, 0, 127);
                    self->project.actions.push ({ Action::control, (std::uint8_t) (self->project.globals.controlChannel & 15), (std::uint8_t) (16 + which), v });
                } });
            }
            return all;
        }
        case View::global:
        {
            const auto pages = globalPages();
            return pages[std::min ((size_t) globalPage, pages.size() - 1)].knobs;
        }
        case View::projects:
            return action == 1 && asksColumn >= 0 ? naming ({ acts ({ "LOAD", "SAVE", "INIT" }) }) : std::vector<Knob> { acts ({ "LOAD", "SAVE", "INIT" }) };
        case View::patterns:
            if (action == 1 && asksColumn >= 0)
                return naming ({ acts ({ "PLAY", "COPY", "CLEAR" }) });
            return { acts ({ "PLAY", "COPY", "CLEAR" }), { "WHEN", launches[std::min<size_t> (project.launch, 3)], [self] (int by) { move (self->project.launch, by, 0, launchAt::count - 1); } } };
        default:
        {
            auto& isOn = project.content().isChained[(size_t) track];
            return { acts ({ "PLAY", "EDIT", "DEL" }), {}, { "WHEN", launches[std::min<size_t> (project.slotLaunch, 3)], [self] (int by) { move (self->project.slotLaunch, by, 0, launchAt::count - 1); } },
                     { "CHAIN", isOn != 0 ? "ON" : "OFF", [&isOn] (int by) { isOn = by > 0 ? 1 : 0; } } };
        }
    }
}

void Sq64Surface::turn (int knob, int by)
{
    if (by == 0)
        return;
    if (knob == knobTempo)
    {
        if (zoom >= 0) // the clock divider of the track that is on all the pads
        {
            move (pattern().division, by, 0, numDivisions - 1);
            say (std::string ("DIVISION ") + divisions[pattern().division].name);
            edited();
        }
        else if (! device.followsSong())
        {
            device.setTempo (std::clamp (std::round (device.tempo() * 10.0) / 10.0 + by * (shift() ? 10.0 : 1.0), 30.0, 300.0));
            say ("TEMPO " + number (device.tempo(), 1));
        }
        else
            say ("TEMPO IS THE SONG'S");
        return;
    }
    if (knob == knobSwing)
    {
        const int size = shift() ? 5 : 1;
        if (zoom >= 0)
        {
            auto& s = pattern().swing;
            const int to = (s == 0 ? 50 : s.get()) + by * size;
            s = (std::uint8_t) std::clamp (to, 25, 75);
            say ("TRACK SWING " + percent (s));
            edited();
        }
        else
        {
            device.setSwing (std::clamp (std::round (device.swing()) + by * size, 25.0, 75.0));
            say ("SWING " + percent ((int) std::lround (device.swing())));
        }
        return;
    }
    const auto all = knobs();
    if (const int i = knob - knobParam1; i >= 0 && i < (int) all.size() && all[(size_t) i].turn)
    {
        messageFor = 0;
        // Settings with few places take one a click; a fast turn may run through numbers.
        all[(size_t) i].turn (by);
        if (view != View::control)
            edited();
    }
}

// ---- What is seen

std::string Sq64Surface::whereItIs() const
{
    std::string text { "ABCD"[track] };
    if (track == drumTrack)
        text += std::to_string (drum + 1);
    text += " PTN" + std::to_string (patternOf (line()) + 1);
    text += std::string (" ") + divisions[std::min<size_t> (pattern().division, numDivisions - 1)].name;
    return text;
}

Sq64Surface::Screen Sq64Surface::screen() const
{
    Screen s;
    const auto all = knobs();
    for (size_t i = 0; i < std::min<size_t> (4, all.size()); ++i)
        s.fields[i] = { all[i].name, all[i].value };
    if (copyLine >= 0)
        s.line = "COPY STEP: WHERE TO?";
    else if (asksColumn >= 0 && view == View::chain)
        s.line = "SLOT " + std::to_string (asksColumn + 1) + ": WHICH PTN?";
    else if (asksColumn >= 0)
    {
        std::string name;
        for (int i = 0; i < Name::size; ++i)
            name += Name::letter (newName, i);
        s.line = action == 1 ? name + " 1=OK 4=NO" : view == View::projects ? "1SAVED 2NOW 3ALL 4NO" : "CLEAR? 1=OK 4=NO";
    }
    else if (messageFor > 0)
        s.line = message;
    else if (project.stepLine >= 0)
        s.line = "STEP " + std::to_string (project.stepAt + 1) + "/" + std::to_string (pattern (project.stepLine).numSteps());
    else if (view == View::global)
    {
        const auto pages = globalPages();
        s.line = (zoom >= 0 ? std::string { "ABCD"[zoom] } + (zoom == drumTrack && globalDrum >= 0 ? std::to_string (globalDrum + 1) : "") + " " : std::string()) + pages[std::min ((size_t) globalPage, pages.size() - 1)].title;
    }
    else if (view == View::projects)
        s.line = "PROJECT " + std::to_string (device.currentProject() + 1) + " " + device.projectName (device.currentProject());
    else if (view == View::control)
        s.line = "CONTROL MAP " + std::to_string (project.globals.controlMap + 1);
    else
        s.line = whereItIs();
    s.line = s.line.substr (0, 21);
    return s;
}

Sq64Surface::Colour Sq64Surface::stepColour (Spot at) const
{
    const auto& p = pattern (at.line);
    if (at.step >= p.numSteps())
        return 0;
    const auto& step = p.steps[(size_t) at.step];
    if (project.stepOn[(size_t) at.line] == at.step)
        return white;
    if (heldSteps != 0 && heldLine == at.line && (heldSteps & bit (at.step)))
        return blinks() ? white : step.isOn() ? red : faint;
    if (view == View::mod && project.globals.showsValues != 0)
    {
        const int level = step.getSound().mod;
        return (Colour) (0x20 + (0xff - 0x20) * level / Sound::modUnits) << 16 | (Colour) (0x3b * level / Sound::modUnits) << 8 | (Colour) (0x3b * level / Sound::modUnits);
    }
    return step.isOn() ? red : 0;
}

Sq64Surface::Colour Sq64Surface::padColour (int column, int row) const
{
    if (heldKey == keyD && column < 4)
        return row * 4 + column == drum ? white : dimRed;
    if (shift() && view != View::keyboard && view != View::chain)
    {
        if (column < 4)
            return device.isMuted (numMelody + row * 4 + column) ? red : faint;
        const auto& p = pattern (lineOf (row));
        const int d = p.division + (isTriplet (p.division) ? 1 : 0);
        bool isOn = false;
        switch (column)
        {
            case shiftReverse:  isOn = p.isReversed != 0; break;
            case shiftBounce:   isOn = p.getOrder() == Order::bounce; break;
            case shiftStoch:    isOn = p.getOrder() == Order::stochastic; break;
            case shiftRandom:   isOn = p.getOrder() == Order::random; break;
            case shift32: case shift16: case shift8: case shift4: isOn = d == (column - shift32) * 2 + 2; break;
            case shiftTriplets: isOn = isTriplet (p.division); break;
            case shiftFree:     isOn = p.isFree != 0; break;
            default: break;
        }
        return isOn ? red : faint;
    }
    switch (view)
    {
        case View::gate: case View::pitch: case View::mod: return stepColour (spotOf (column, row));
        case View::loop:
        {
            const auto at = spotOf (column, row);
            const auto loop = project.loops[(size_t) at.line].steps.get();
            if (const auto c = stepColour (at); c == white)
                return c;
            return (loop & bit (at.step)) != 0 ? (blinks() ? red : dimRed) : pattern (at.line).steps[(size_t) at.step].isOn() && at.step < pattern (at.line).numSteps() ? (loop != 0 ? faint : dimRed) : 0;
        }
        case View::keyboard:
        {
            const bool byStep = project.stepLine >= 0;
            const int at = track == drumTrack ? stepOfDrumPads (column, row) : row == 0 ? topStep (column) : -1;
            if (at >= 0)
                return byStep && at == project.stepAt ? (blinks() ? white : 0) : stepColour ({ line(), at });
            if (track == drumTrack)
            {
                int velocity = 100;
                const int d = drumOfPad (column, row, velocity);
                if (d < 0)
                    return 0;
                if (project.stepOn[(size_t) (numMelody + d)] >= 0 && pattern (numMelody + d).steps[(size_t) project.stepOn[(size_t) (numMelody + d)]].isOn() && ! device.isMuted (numMelody + d))
                    return white;
                return d == drum ? red : dimRed;
            }
            const int note = noteOfPad (column, row);
            if (note < 0)
                return 0;
            if (heldSteps != 0 && NoteSet::has (pattern().steps[(size_t) firstOf (heldSteps)].getNotes(), note))
                return white;
            if (note == playingNote)
                return white;
            const int within = note % 12;
            const bool isBlack = within == 1 || within == 3 || within == 6 || within == 8 || within == 10;
            const auto& p = pattern();
            if (! p.scaleOnRoot().has (note))
                return 0;
            if (within == p.root % 12)
                return red;
            if ((Keyboard) project.globals.keyboard.get() == Keyboard::keys && (isBlack ? row == 3 : row == 1))
                return 0; // as a keyboard: the black keys above, the white ones below
            return p.scale == 0 && isBlack ? faint : dimRed;
        }
        case View::control:
            return controls[(size_t) (row * columns + column)] != 0 ? red : faint;
        case View::global:
        {
            if (zoom == drumTrack && column < 4)
                return row * 4 + column == globalDrum ? white : dimRed;
            if (isHeld (keyControl) && column >= 12)
                return row * 4 + column - 12 == project.globals.controlMap ? white : dimRed;
            const auto pages = globalPages();
            for (size_t i = 0; i < pages.size(); ++i)
                if (pages[i].column == column && pages[i].row == row)
                    return (int) i == std::min (globalPage, (int) pages.size() - 1) ? red : dimRed;
            return 0;
        }
        case View::projects:
        {
            const int slot = row * columns + column;
            if (asksColumn == column && asksRow == row)
                return blinks() ? white : 0;
            return slot == device.currentProject() ? red : device.hasProject (slot) ? dimRed : 0;
        }
        case View::patterns:
        {
            if (asksColumn == column && asksRow == row)
                return blinks() ? white : 0;
            const auto which = ofTrack (row, column);
            const bool isOn = patternOf (which[0].first) == column, hasSteps = std::any_of (which.begin(), which.end(), [this] (const auto& w)
            {
                const auto& steps = project.content().patterns[(size_t) w.first][(size_t) w.second].steps;
                return std::any_of (steps.begin(), steps.end(), [] (const Step& s) { return s.isOn(); });
            });
            return isOn ? (project.isWaiting[(size_t) which[0].first] != 0 && blinks() ? dimRed : red) : hasSteps ? dimRed : faint;
        }
        default: // the chain
        {
            const auto& c = project.content();
            if (asksColumn >= 0)
                return row != asksRow ? 0 : asksColumn < c.lengthOf (row) && c.chains[(size_t) row][(size_t) asksColumn] == column + 1 ? red : dimRed;
            if (column >= c.lengthOf (row))
                return 0;
            if (project.slotOn[(size_t) row] == column)
                return red;
            return project.slotNext[(size_t) row] == column && blinks() ? white : dimRed;
        }
    }
}

Sq64Surface::Light Sq64Surface::keyLight (Key k) const
{
    const auto lit = [] (bool on) { return on ? Light::on : Light::dim; };
    if (k >= keyA && k <= keyD)
    {
        const int t = k - keyA;
        if (view == View::control)
            return lit (controls[(size_t) (controlTracks + t)] != 0);
        if (waitsForTrack)
            return blinks() ? Light::white : Light::off;
        if (shift() && view != View::keyboard)
            return device.isMuted (t == drumTrack ? numMelody : t) ? Light::on : Light::dim;
        if (heldKey == k)
            return Light::white;
        return view == View::keyboard ? lit (t == track) : lit (zoom == t || (zoom < 0 && t == track && isStepView()));
    }
    if (k >= keyBar1 && k <= keyBar4)
    {
        const int b = k - keyBar1;
        if (asksColumn >= 0 && view != View::chain)
            return (b == 0 || b == 3 || (view == View::projects && action == 2)) ? (blinks() ? Light::on : Light::dim) : Light::off;
        if (view == View::control)
            return lit (b == bar);
        if (! isStepView() && view != View::keyboard && view != View::loop)
            return Light::dim;
        if (zoom < 0 || view == View::keyboard)
            return b == bar ? Light::on : project.stepOn[(size_t) line()] / barSteps == b && project.stepOn[(size_t) line()] >= 0 ? Light::white : Light::dim;
        return lit (b * barSteps < pattern().numSteps());
    }
    switch (k)
    {
        case keyTap:      return lit (device.isRunning() && ticks % 10 < 3);
        case keyRec:      return project.stepLine >= 0 || project.isRecording != 0 || waitsForTrack ? (blinks() || (project.isRecording != 0 && device.isRunning()) ? Light::on : Light::dim) : Light::dim;
        case keyStop:     return Light::dim;
        case keyPlay:     return lit (device.isRunning());
        case keyControl:  return isHeld (k) ? Light::white : lit (view == View::control);
        case keyGate:     return isHeld (k) ? Light::white : lit (view == View::gate);
        case keyPitch:    return isHeld (k) ? Light::white : lit (view == View::pitch || view == View::keyboard);
        case keyMod:      return lit (view == View::mod);
        case keyLoop:     return std::any_of (project.loops.begin(), project.loops.end(), [] (const Loop& l) { return l.steps != 0; }) && view != View::loop ? (blinks() ? Light::on : Light::dim) : lit (view == View::loop);
        case keyGlobal:   return lit (view == View::global);
        case keyProjects: return isHeld (k) ? Light::white : lit (view == View::projects);
        case keyPatterns: return isHeld (k) ? Light::white : view == View::chain ? (blinks() ? Light::on : Light::dim) : lit (view == View::patterns);
        case keyShift:    return copyLine >= 0 || latchedShift ? (blinks() ? Light::on : Light::dim) : lit (shift());
        default:          return Light::dim;
    }
}

void Sq64Surface::second()
{
    ++ticks;
    if (messageFor > 0)
        --messageFor;
}

void Sq64Surface::projectWasLoaded()
{
    heldSteps = 0;
    copyLine = -1;
    asksColumn = -1;
    cleared = {};
    loopFirst = loopLast = loopLine = -1;
    project.letGo();
}

// ---- What it says of itself

std::string Sq64Surface::keyHint (Key k) const
{
    switch (k)
    {
        case keyTap:      return "TAP: press it three times or more in time to set the tempo";
        case keyRec:      return project.stepLine >= 0 ? "REST: leaves this step empty and goes to the next" : "REC: while it plays, writes what you play. While it is stopped: press it, then A to D, to write one step after another";
        case keyStop:     return project.stepLine >= 0 ? "STOP: ends the step recording" : "STOP";
        case keyPlay:     return project.stepLine >= 0 ? "PLAY: on to the next step, tied to the one before if a pad is held" : "PLAY";
        case keyControl:  return "CONTROL: the pads and knobs control another device over MIDI";
        case keyGate:     return "GATE: steps on and off. Right-click it, then a step, to tie the step to the next";
        case keyPitch:    return "PITCH: the notes of the steps. Press it again for the keyboard, or for the drum pads of track D";
        case keyMod:      return "MOD: a value for each step, sent as loudness or as a controller, and to the MOD socket";
        case keyLoop:     return "LOOP: a few steps round and round";
        case keyBar1: case keyBar2: case keyBar3: case keyBar4: return "BAR " + std::to_string (k - keyBar1 + 1) + ": which sixteen of the 64 steps the pads show";
        case keyGlobal:   return "GLOBAL: how it is set up. Press it again for the next page; choose A to D first for a track's own";
        case keyProjects: return "PROJECTS: load, save or empty one of the 64. Right-click it to see their names";
        case keyPatterns: return "PATTERNS: sixteen for each track. With SHIFT: chains of them";
        case keyShift:    return "SHIFT: the words under the pads; it stays until pressed again. With steps held it copies them";
        case keyD:        return "TRACK D, the drums: all 64 steps of one on the pads; again for a row each. Right-click it, then one of the 16 pads on the left, to choose the drum";
        default:          return std::string ("TRACK ") + "ABC"[k - keyA] + ": all its 64 steps on the pads; again for a row each. With SHIFT: mute";
    }
}

std::string Sq64Surface::knobHint (int knob) const
{
    if (knob == knobTempo)
        return zoom >= 0 ? "TEMPO: how fast this track goes, " + std::string (divisions[std::min<size_t> (pattern().division, numDivisions - 1)].name) : "TEMPO: " + number (device.tempo(), 1) + (device.followsSong() ? ", the song's" : "") + ".  With a track chosen, that track's division";
    if (knob == knobSwing)
        return "SWING: " + percent (zoom >= 0 && pattern().swing != 0 ? pattern().swing.get() : (int) std::lround (device.swing())) + ".  With a track chosen, that track's own";
    const auto all = knobs();
    const int i = knob - knobParam1;
    if (i < 0 || i >= (int) all.size() || all[(size_t) i].name.empty())
        return "PARAM " + std::to_string (i + 1) + " does nothing here";
    return "PARAM " + std::to_string (i + 1) + "  " + all[(size_t) i].name + " " + all[(size_t) i].value + ".  Drag or use the wheel" + (isStepView() && heldSteps == 0 ? ".  For one step: right-click its pad first" : "");
}

std::string Sq64Surface::padHint (int column, int row) const
{
    if (shift() && view != View::keyboard && view != View::chain)
    {
        static const char* const names[] = { "", "", "", "", "REVERSE", "BOUNCE: there and back", "STOCH.: a random walk, with other odds each time it is switched on", "RAND.: any step next", "1/32", "1/16", "1/8", "1/4",
                                             "TRIPLETS", "RESYNC.: to its first step now", "POLYRHYTHM: does not begin again with the longest track", "CLEAR: again takes it back" };
        if (column < 4)
            return "Mute drum " + std::to_string (row * 4 + column + 1);
        return std::string ("Track ") + "ABCD"[row] + ": " + names[column];
    }
    switch (view)
    {
        case View::gate: case View::pitch: case View::mod: case View::loop:
        {
            const auto at = spotOf (column, row);
            const auto& step = pattern (at.line).steps[(size_t) at.step];
            std::string text = std::string ("Track ") + "ABCD"[trackOf (at.line)] + (at.line >= numMelody ? " drum " + std::to_string (at.line - numMelody + 1) : "") + ", step " + std::to_string (at.step + 1);
            if (step.isOn() && at.line < numMelody)
                for (int i = 0; i < NoteSet::count (step.notes); ++i)
                    text += (i == 0 ? ": " : " ") + noteName (NoteSet::at (step.notes, i));
            return text + (view == View::gate ? ".  Click: on or off; right-click: hold it for the knobs" : view == View::loop ? ".  Click the first and then the last; the last again lets go" : ".  Click it, then turn the knobs");
        }
        case View::keyboard:
        {
            int velocity = 100;
            if (const int d = track == drumTrack ? drumOfPad (column, row, velocity) : -1; d >= 0)
                return "Drum " + std::to_string (d + 1);
            if (const int note = track == drumTrack ? -1 : noteOfPad (column, row); note >= 0)
                return noteName (note) + (heldSteps != 0 ? ": on or off in the steps held" : "");
            return "Steps: click one, then its notes";
        }
        case View::control:  return "Control pad " + std::to_string (row * columns + column + 1);
        case View::projects: return "Project " + std::to_string (row * columns + column + 1) + (device.hasProject (row * columns + column) ? " " + device.projectName (row * columns + column) : ", empty");
        case View::patterns: return std::string ("Track ") + "ABCD"[row] + ", pattern " + std::to_string (column + 1);
        case View::chain:    return std::string ("Track ") + "ABCD"[row] + ", slot " + std::to_string (column + 1) + " of its chain";
        default:
        {
            const auto pages = globalPages();
            for (const auto& p : pages)
                if (p.column == column && p.row == row)
                    return p.title;
            return zoom == drumTrack && column < 4 ? "Drum " + std::to_string (row * 4 + column + 1) + "'s own settings" : "";
        }
    }
}
} // namespace omega::sq64
