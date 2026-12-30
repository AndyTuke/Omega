#include "UI/OxiOneSurface.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

namespace omega::oxione
{
namespace
{
constexpr const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
std::string noteName (int n) { return noteNames[n % 12] + std::to_string (n / 12 - 2); }
std::string percent (int v) { return std::to_string (v) + "%"; }
std::string signedText (int v) { return (v > 0 ? "+" : "") + std::to_string (v); }
std::string sequencerName (int s) { return "SEQ" + std::to_string (s + 1); }

std::string gateText (int g) { return g == gate::tie ? "TIE" : g == gate::legato ? "LEG" : percent (g); }
std::string whenText (int c)
{
    if (c <= when::always)
        return percent (c);
    if (c < when::before)
    {
        const bool inverted = c >= when::firstNotRatio;
        const auto& r = when::ratios[(size_t) (c - (inverted ? when::firstNotRatio : when::firstRatio))];
        return (inverted ? "!" : "") + std::to_string (r.turn) + ":" + std::to_string (r.of);
    }
    constexpr const char* names[] = { "PRE", "!PRE", "1st", "!1st", "FLOW", "!FLOW" };
    return names[c - when::before];
}

// A colour made darker, or lighter towards white.
OxiOneSurface::Colour shade (OxiOneSurface::Colour c, float by)
{
    OxiOneSurface::Colour out = 0;
    for (int at = 0; at < 24; at += 8)
    {
        const auto v = (float) ((c >> at) & 255);
        out |= (OxiOneSurface::Colour) std::clamp (by <= 1.0f ? v * by : v + (255.0f - v) * (by - 1.0f), 0.0f, 255.0f) << at;
    }
    return out;
}
constexpr OxiOneSurface::Colour white = 0xf4f4ff, red = 0xff3040, yellow = 0xffd040, mutedPurple = 0x3a1c5c, orange = 0xff8a30;

std::string textOfSend (int to)
{
    return to == send::nothing ? "Off" : to == send::bend ? "Bend" : to == send::pressure ? "Press" : "CC" + std::to_string (to - send::firstController);
}
std::string textOfSource (int s) { return s < numModLanes ? "MOD" + std::to_string (s + 1) : "LFO" + std::to_string (s - numModLanes + 1); }
std::string textOfRate (int rate) // of an LFO: how long one turn takes, or its own speed
{
    constexpr const char* turns[numDivisions] = { "4 Bar", "2 Bar", "1 Bar", "1/2", "1/2t", "1/4", "1/4t", "1/8", "1/8t", "1/16" };
    if (rate < 0)
        return turns[std::clamp (rate + numDivisions, 0, numDivisions - 1)];
    char text[8];
    const double hertz = 0.02 * std::pow (1000.0, rate * 0.01);
    std::snprintf (text, sizeof (text), hertz < 10.0 ? "%.2fH" : "%.1fH", hertz);
    return text;
}
int cycled (int v, int by, int count) { return ((v + by) % count + count) % count; }
template <typename T> void nudgeCell (Cell<T>& c, int by, int low, int high) { c = (T) std::clamp ((int) c.get() + by, low, high); }

bool staysDown (Key k) { return k == keyShift || k == keyInit || k == keyEnd || k == keyCopy || k == keyPaste || k == keyMute || k == keyFlow; }
bool isUsedUp (Key k) { return k == keyInit || k == keyEnd || k == keyCopy || k == keyPaste; }
} // namespace

OxiOneSurface::OxiOneSurface (Project& p, Device& d) : project (p), device (d) {}

OxiOneSurface::Colour OxiOneSurface::sequencerColour (int s)
{
    constexpr Colour colours[numSequencers] = { 0xb48cff, 0x4f8dff, 0xff6fd0, 0xffc940, 0xff8a3c, 0x35d6e6, 0x50e6a0, 0xe04cff };
    return colours[s & 7];
}

// The scale's note on the lowest row: the root's own, moved by whole octaves.
int OxiOneSurface::baseDegree() const { return scale().degree (pattern().root) + octave * scale().degrees(); }

Pattern& OxiOneSurface::edit()
{
    if (! project.inSong (selected()) && ! std::exchange (gestureSaved, true)) // what the song plays is its own copy, gone when the song is made anew
        remember (selected());
    edited();
    return pattern();
}

void OxiOneSurface::remember (int s)
{
    past.push_back ({ s, copyOf (s), nullptr, project.slot[(size_t) s] });
    if (past.size() > 15)
        past.erase (past.begin());
    future.clear();
}

void OxiOneSurface::projectWasLoaded()
{
    past.clear();
    future.clear();
    heldLow = heldHigh = 0;
    menu = Menu::none;
    view = View::steps;
    wantedMode = -1;
    page = songPage = songColumn = 0;
    snapshot = nullptr;
}

template <typename F> void OxiOneSurface::changeSteps (F&& f)
{
    auto& p = edit();
    auto& steps = p.steps[(size_t) line()];
    for (int i = 0; ! isPlayer() && i < maxSteps; ++i)
        if (anyHeld() ? isHeld (i) : steps[(size_t) i].isOn())
            f (steps[(size_t) i]);
}

// ---- Pads

void OxiOneSurface::padDown (int column, int padRow, bool held)
{
    const std::lock_guard guard (project.lock);
    gestureSaved = false;
    lastKnob = -1;
    pressedColumn = column;
    pressedRow = padRow;
    switch (view)
    {
        case View::keys:
            isChords() && (column >= 12 || padRow == 0) ? pressChordPad (column, padRow, held) : playKey (column, padRow);
            return;
        case View::load:
        case View::save:     pressSlot (column, padRow); return;
        case View::sockets:  pressSocket (column, padRow); return;
        case View::song:         pressSong (column, padRow, held); return;
        case View::songPatterns: pressSongPattern (column, padRow); return;
        case View::loop:         pressLoop (column, padRow); return;
        case View::perform:      pressPerform (column, padRow); return;
        case View::steps:
            if (isPlayer())
                return say (pattern().clip == nullptr ? "SHIFT+PERF: FILE" : "PLAYS A FILE");
            isMatrix() ? pressMatrix (column, padRow, held) : hasStages() ? pressStage (column, padRow, held) : pressStep (column, padRow, held); return;
        case View::lane:     pressLane (column, padRow); return;
        case View::mods:
            if (held)
                hold (stepOf (column), ! isHeld (stepOf (column)));
            else
                pressMod (column, padRow, true);
            return;
        default:             pressLevel (column, padRow, true); return;
    }
}

// INIT and then its first step, or END and its last.
void OxiOneSurface::setEnds (int at)
{
    edit();
    auto& t = track();
    if (isDown (keyInit))
    {
        t.init = (std::uint8_t) at;
        t.end = (std::uint8_t) std::max<int> (at, t.end);
    }
    else
    {
        t.end = (std::uint8_t) at;
        t.init = (std::uint8_t) std::min<int> (at, t.init);
    }
    say (sequencerName (selected()) + ": " + std::to_string (t.first() + 1) + " to " + std::to_string (t.first() + t.length()));
    letGo (keyInit);
    letGo (keyEnd);
}

void OxiOneSurface::pressStep (int column, int padRow, bool held)
{
    const int at = stepOf (column);
    const bool isMany = pattern().rows() > 1;
    const int wasRow = row();
    if (isMany)
    {
        project.selectedRow = (std::uint8_t) (rows - 1 - padRow); // the first line is at the bottom
        if (wasRow != row())
            heldLow = heldHigh = 0;
    }
    if (isDown (keyInit) || isDown (keyEnd))
        return setEnds (at);
    if (isDown (keyMute))
    {
        edit();
        if (isMany && column == 0)
            track().muted = track().muted ? 0 : 1;
        else
            step (at).changeSound ([] (Sound& s) { s.muted = ! s.muted; });
        return;
    }
    if (isTune() && ! isDown (keyCopy) && ! isDown (keyPaste))
        return pressTune (column, padRow, true);
    if (isDown (keyCopy)) { copyFrom (at); letGo (keyCopy); return; }
    if (isDown (keyPaste)) { pasteTo (at); letGo (keyPaste); return; }

    const int note = isMany ? (int) track().note : noteOfRow (padRow);
    if (held)
    {
        if (! step (at).isOn())
            placeNote (at, note);
        hold (at, ! isHeld (at));
        if (! anyHeld())
            menu = Menu::none;
        else if (menu != Menu::stepHeld)
            open (Menu::stepHeld);
        return;
    }
    if (isMany && column == 0 && wasRow != row())
        return; // the first press on another line only chooses it

    if (isDown (keyFlow) && ! step (at).isOn())
    {
        placeNote (at, note);
        step (at).changeSound ([] (Sound& s) { s.trig = when::flow; });
        return;
    }
    const bool removes = isMany ? step (at).isOn() : Notes::has (step (at).notes, note);
    if (removes)
    {
        edit();
        auto& s = step (at);
        s.notes = isMany ? 0 : Notes::without (s.notes, note);
        if (! s.isOn())
        {
            s = Step();
            hold (at, false);
        }
    }
    else
        placeNote (at, note);
}

void OxiOneSurface::placeNote (int at, int note)
{
    auto& p = edit();
    const bool replaces = p.mostNotes() == 1;
    auto& s = step (at);
    s.notes = replaces ? Notes::only (note) : Notes::with (s.notes, note, p.mostNotes());
    lastNote = note;
    if (isChords())
        s.chord = project.handChord.get();
    if (previews && ! device.isRunning())
    {
        endKey();
        playedNote = note;
        playedRow = line();
        playedSequencer = selected();
        project.actions.push ({ Action::noteOn, (std::uint8_t) playedSequencer, (std::uint8_t) playedRow, (std::uint8_t) note, (std::uint8_t) s.getSound().velocity });
    }
}

// Dragged along a line, a note is tied from the pad it began on to this one.
void OxiOneSurface::tieTo (int column)
{
    const int from = stepOf (std::min (pressedColumn, column)), to = stepOf (std::max (pressedColumn, column));
    const int note = pattern().rows() > 1 ? (int) track().note : noteOfRow (pressedRow);
    auto& p = edit();
    auto& steps = p.steps[(size_t) line()];
    const auto velocity = steps[(size_t) from].getSound().velocity;
    for (int i = from; i <= to; ++i)
    {
        auto& s = steps[(size_t) i];
        s.notes = p.mostNotes() == 1 ? Notes::only (note) : Notes::with (s.notes, note, p.mostNotes());
        s.changeSound ([&] (Sound& sound) { sound.velocity = velocity; sound.gate = i < to ? (int) gate::tie : std::min<int> (sound.gate, gate::longest); });
    }
}

void OxiOneSurface::padDrag (int column, int padRow)
{
    const std::lock_guard guard (project.lock);
    if (pressedColumn < 0)
        return;
    switch (view)
    {
        case View::keys:
            if (! isChords() || (column < 12 && padRow > 0 && pressedColumn < 12 && pressedRow > 0))
                playKey (column, padRow);
            break;
        case View::lane: pressLane (column, padRow); break;
        case View::mods: if (gestureSaved && ! anyHeld()) pressMod (column, padRow, false); break;
        case View::steps:
            if (isMatrix() || hasStages() || isPlayer())
                break;
            if (isTune())
            {
                if (gestureSaved && column >= 0 && column != 12 && pressedColumn != 12)
                    pressTune (column, padRow, false);
                break;
            }
            if (isDown (keyMute) || isDown (keyInit) || isDown (keyEnd) || anyHeld())
                break;
            if (! gestureSaved && ! step (stepOf (pressedColumn)).isOn())
                break; // the press only chose the line, set an end, pasted...
            tieTo (column);
            break;
        case View::velocity: case View::gates: case View::repeats: pressLevel (column, padRow, false); break;
        default: break; // the others have nothing to draw
    }
}

void OxiOneSurface::padUp()
{
    const std::lock_guard guard (project.lock);
    pressedColumn = pressedRow = -1;
    endKey();
}

// The bars of the column editors: a pad sets its step's level.
void OxiOneSurface::pressLevel (int column, int padRow, bool canRemove)
{
    const int at = stepOf (column), level = rows - padRow; // 1 to 8
    auto& p = edit();
    if (at >= p.mostSteps (line()))
        return;
    auto& s = p.steps[(size_t) line()][(size_t) at];
    if (! s.isOn())
    {
        if (! canRemove)
            return; // dragged across, it only shapes what is there
        s.notes = Notes::only (p.rows() > 1 ? (int) track().note : lastNote);
    }
    else if (canRemove && level == 1)
    {
        const auto now = s.getSound();
        const bool isLowest = view == View::velocity ? now.velocity <= 16 : view == View::gates ? now.gate <= 14 : now.repeats <= 1;
        if (isLowest)
        {
            s = Step();
            return;
        }
    }
    s.changeSound ([&] (Sound& sound)
    {
        if (view == View::velocity)    sound.velocity = std::min (127, level * 16);
        else if (view == View::gates)  sound.gate = level == rows ? (int) gate::tie : level * 14;
        else                           sound.repeats = level;
    });
}

// ---- Modulation

void OxiOneSurface::pressMod (int column, int padRow, bool canClear)
{
    const int at = stepOf (column);
    if (isDown (keyInit) || isDown (keyEnd))
    {
        const bool begins = isDown (keyInit);
        edit();
        auto& lane = modNow();
        if (lane.linked) // from now on it goes round on its own
        {
            lane.init = (std::uint8_t) pattern().tracks[0].first();
            lane.end = (std::uint8_t) (pattern().tracks[0].first() + pattern().tracks[0].length() - 1);
            lane.linked = 0;
        }
        (begins ? lane.init : lane.end) = (std::uint8_t) at;
        if (begins ? lane.end < at : lane.init > at)
            (begins ? lane.end : lane.init) = (std::uint8_t) at;
        letGo (begins ? keyInit : keyEnd);
        gestureSaved = false; // a drag after it draws nothing
        return;
    }
    if (canClear)
        drawsDown = isDown (keyShift);
    letGo (keyShift);
    edit();
    auto& value = modNow().steps[(size_t) at];
    if (drawsDown && modNow().low >= 0)
        modNow().low = -127; // or nothing below nought would go out
    const int now = ((drawsDown ? padRow + 1 : rows - padRow) * 100 + rows / 2) / rows * (drawsDown ? -1 : 1);
    value = (std::int8_t) (canClear && value == now && std::abs (now) < 20 ? 0 : now);
}

// The knob of a lane: the steps held, or all of it. While REC is on and it plays, it draws.
void OxiOneSurface::turnMod (int which, int by)
{
    modLane = which;
    auto& p = edit();
    auto& lane = p.mods[(size_t) which];
    if (anyHeld())
        for (int i = 0; i < maxSteps; ++i)
        {
            if (isHeld (i))
                nudgeCell (lane.steps[(size_t) i], by, -100, 100);
        }
    else if (project.recording && device.isRunning())
    {
        handAt = std::clamp (handAt + by, -100, 100);
        project.hands[(size_t) which] = (std::int16_t) handAt;
    }
    else
        nudgeCell (lane.offset, by, -100, 100);
}

void OxiOneSurface::randomMod()
{
    edit();
    auto& lane = modNow();
    ++seed;
    const float low = lane.low < 0 ? -100.0f : 0.0f;
    for (int i = 0; i < maxSteps; ++i)
        lane.steps[(size_t) i] = (std::int8_t) std::lround (low + luck (i, seed, 120) * (100.0f - low));
    say ("MOD " + std::to_string (modLane + 1) + " RANDOM");
}

std::vector<OxiOneSurface::Knob> OxiOneSurface::modKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    std::vector<Knob> all;
    for (int i = 0; i < numModLanes; ++i)
    {
        const auto& lane = pattern().mods[(size_t) i];
        const bool draws = project.recording && device.isRunning() && i == modLane;
        all.push_back ({ "Mod" + std::to_string (i + 1), lane.muted ? "Mute" : signedText (anyHeld() ? (int) lane.steps[(size_t) firstHeld()] : draws ? handAt : (int) lane.offset), [self, i] (int by) { self->turnMod (i, by); }, {} });
    }
    return all;
}

OxiOneSurface::Colour OxiOneSurface::modColour (int column, int padRow) const
{
    const auto& lane = modNow();
    const auto& t = pattern().tracks[0];
    const int at = stepOf (column), value = lane.steps[(size_t) at], up = rows - padRow, under = padRow + 1;
    const int first = lane.linked ? t.first() : (int) lane.init, last = lane.linked ? t.first() + t.length() - 1 : (int) lane.end;
    const auto own = sequencerColour (selected());
    const auto levelOf = [] (int v) { return v == 0 ? 0 : std::max (1, (std::abs (v) * rows + 50) / 100); };
    const bool playing = device.isRunning() && project.lanesOn[(size_t) modLane] == at;
    Colour c = 0;
    if (value > 0 && up <= levelOf (value))       c = own;
    else if (value < 0 && under <= levelOf (value)) c = red;
    else if (lane.offset > 0 && up == levelOf (lane.offset))   c = shade (white, 0.6f);
    else if (lane.offset < 0 && under == levelOf (lane.offset)) c = 0xc06080;
    else if ((column == 0 || column == columns - 1) && up == modLane + 1) c = 0x8040e0; // which lane it is
    else c = shade (own, 0.05f);
    if (lane.muted)
        c = shade (c, 0.4f);
    if (isHeld (at) && (value > 0 ? up : under) <= std::max (1, levelOf (value)))
        return white;
    return playing ? (c == shade (own, 0.05f) ? shade (white, 0.3f) : shade (c, 1.5f)) : at >= first && at <= last ? c : shade (c, 0.3f);
}

// ---- A tune made up by luck

void OxiOneSurface::pressTune (int column, int padRow, bool canClear)
{
    auto& tune = edit().tune;
    if (column == 12)
    {
        const auto bit = 1 << (rows - 1 - padRow);
        tune.octaves = (std::uint8_t) (tune.octaves ^ bit);
        if (tune.octaves == 0)
            tune.octaves = (std::uint8_t) bit; // one at the least
        return;
    }
    auto& level = column < 12 ? tune.notes[(size_t) column] : column == 13 ? tune.density : column == 14 ? tune.newPitch : tune.newRhythm;
    const int wanted = rows - padRow;
    level = (std::uint8_t) (canClear && wanted == 1 && level == 1 ? 0 : wanted);
    constexpr const char* names[] = { "DENSITY ", "NEW PITCH ", "NEW RHYTHM " };
    say (column < 12 ? std::string (noteNames[column]) + " " + percent (level * 100 / Luck::most) : names[column - 13] + (level == 0 && column > 13 ? "OFF" : percent (level * 100 / Luck::most)));
}

OxiOneSurface::Colour OxiOneSurface::tuneColour (int column, int padRow) const
{
    const auto& tune = pattern().tune;
    const auto own = sequencerColour (selected());
    const int level = rows - padRow, now = device.isRunning() ? device.playingStep (selected(), 0) : -1;
    if (isDown (keyInit) && stepOf (column) == track().first()) return white;
    if (isDown (keyEnd) && stepOf (column) == track().first() + track().length() - 1) return white;
    Colour c = 0;
    if (column < 12)
    {
        const bool plays = now >= 0 && step (now).isOn() && ! step (now).getSound().muted && Notes::at (step (now).notes, 0) % 12 == column;
        const auto from = scale().has (column + 120) ? own : (Colour) red;
        c = plays ? shade (white, 0.8f) : level <= tune.notes[(size_t) column] ? shade (from, 0.5f + 0.06f * (float) level) : shade (from, 0.05f);
        c = plays && level > tune.notes[(size_t) column] ? shade (white, 0.25f) : c;
    }
    else if (column == 12)
        c = (tune.octaves >> (level - 1)) & 1 ? (level == 4 ? white : yellow) : shade (yellow, level == 4 ? 0.2f : 0.08f);
    else
    {
        const int set = column == 13 ? tune.density : column == 14 ? tune.newPitch : tune.newRhythm;
        const Colour from = column == 13 ? 0x50e6a0 : column == 14 ? orange : 0x35d6e6;
        c = shade (from, level <= set ? 0.9f : 0.07f);
    }
    return now >= 0 && now == stepOf (column) && padRow == 0 ? shade (white, 0.6f) : c;
}

std::string OxiOneSurface::tuneHint (int column, int padRow) const
{
    const auto& tune = pattern().tune;
    if (column < 12)
        return std::string (noteNames[column]) + (scale().has (column + 120) ? ": how likely it is, now " + percent (tune.notes[(size_t) column] * 100 / Luck::most) + ".  The lowest pad again: never" : ": not a note of this scale, so it does not play");
    if (column == 12)
        return "OCTAVE " + signedText (rows - 1 - padRow - 3) + ": click it in or out";
    if (column == 13)
        return "DENSITY: how many of the steps play, now " + percent (tune.density * 100 / Luck::most);
    const int level = column == 14 ? tune.newPitch : tune.newRhythm;
    return std::string (column == 14 ? "NEW PITCH" : "NEW RHYTHM") + ": how many steps are made anew each time round, now " + percent (level * 100 / Luck::most) + ".  The lowest pad again: none, it stays as it is";
}

// ---- A matrix

void OxiOneSurface::setLaneEnd (int at)
{
    edit();
    const auto put = [&] (auto& of)
    {
        if (isDown (keyInit))
        {
            of.init = (std::uint8_t) at;
            of.end = (std::uint8_t) std::max<int> (at, of.end);
        }
        else
        {
            of.end = (std::uint8_t) at;
            of.init = (std::uint8_t) std::min<int> (at, of.init);
        }
        say (std::string (laneInfos[(size_t) laneOn()].name) + ": " + std::to_string (of.first() + 1) + " to " + std::to_string (of.first() + of.length()));
    };
    laneOn() == Lane::trigger ? put (track()) : put (laneNow());
    letGo (keyInit);
    letGo (keyEnd);
}

void OxiOneSurface::pressMatrix (int column, int padRow, bool held)
{
    const bool sameTrack = line() == column / 4;
    project.selectedRow = (std::uint8_t) (column / 4);
    if (! sameTrack)
    {
        heldLow = 0;
        if (menu == Menu::stepHeld)
            menu = Menu::none;
    }
    if (isDown (keyMute))
    {
        edit();
        track().muted = track().muted ? 0 : 1;
        return;
    }
    if (isDown (keyCopy))
    {
        copiedMatrix = std::make_unique<Matrix> (pattern().matrix[(size_t) line()]);
        letGo (keyCopy);
        return say ("TRACK COPIED");
    }
    if (isDown (keyPaste))
    {
        letGo (keyPaste);
        if (copiedMatrix == nullptr)
            return say ("NOTHING COPIED");
        edit().matrix[(size_t) line()] = *copiedMatrix;
        return say ("PASTED");
    }
    if (padRow == rows - 1)
    {
        if (held)
            open (Menu::track);
        return;
    }
    if (padRow >= 4)
    {
        const int kind = (padRow - 4) * 4 + column % 4;
        if (kind >= Lane::numKinds)
            return;
        heldLow = 0;
        if (menu == Menu::stepHeld)
            menu = Menu::none;
        if (sameTrack && laneOn() == kind && kind != Lane::trigger)
            view = View::lane;
        lanes[(size_t) line()] = kind;
        generateFor = -1;
        return;
    }
    const int at = padRow * 4 + column % 4;
    if (isDown (keyInit) || isDown (keyEnd))
        return setLaneEnd (at);
    if (laneOn() == Lane::trigger && ! held)
    {
        edit();
        auto& on = laneNow().steps[(size_t) at].value;
        on = on ? 0 : 1;
        return;
    }
    const bool wasHeld = isHeld (at);
    if (! held)
        heldLow = 0;
    hold (at, ! wasHeld);
    menu = anyHeld() ? Menu::stepHeld : Menu::none;
}

// One lane over all the pads: a bar for each step.
void OxiOneSurface::pressLane (int column, int padRow)
{
    if (isDown (keyInit) || isDown (keyEnd))
        return setLaneEnd (column);
    const auto& of = laneInfos[(size_t) laneOn()];
    edit();
    laneNow().steps[(size_t) column].value = (std::int8_t) std::clamp (of.barFrom + of.barStep * (rows - 1 - padRow), of.low, of.high);
}

namespace
{
std::string laneText (int kind, int v)
{
    switch (kind)
    {
        case Lane::trigger:   return v ? "On" : "Off";
        case Lane::note: case Lane::interval: case Lane::octave: return signedText (v);
        case Lane::gate:      return gateText (v);
        case Lane::chance: case Lane::glide: return percent (v);
        case Lane::retrigger: return v == 0 ? "Skip" : std::to_string (v);
        default:              return std::to_string (v);
    }
}
} // namespace

OxiOneSurface::Colour OxiOneSurface::laneColour (int kind, int v) const
{
    const auto far = [] (int by, int most) { return 0.35f + 0.65f * std::min (1.0f, (float) std::abs (by) / (float) most); };
    switch (kind)
    {
        case Lane::trigger:   return v ? white : shade (white, 0.08f);
        case Lane::note:      return v == 0 ? shade (yellow, 0.12f) : shade (v > 0 ? yellow : red, far (v, 12));
        case Lane::interval:  return v == 0 ? shade (0xff6fa0, 0.12f) : shade (v > 0 ? 0xff6fa0 : red, far (v, 7));
        case Lane::pulses:    return shade (orange, v <= 1 ? 0.12f : far (v, 9));
        case Lane::velocity:  return shade (0x50e6a0, 0.15f + 0.85f * (float) v / 127.0f);
        case Lane::octave:    return v == 0 ? shade (0x4f8dff, 0.12f) : shade (v > 0 ? 0x4f8dff : red, far (v, 4));
        case Lane::gate:      return shade (0xa060ff, 0.2f + 0.8f * (float) v / 101.0f);
        case Lane::chance:    return shade (0x8040ff, v >= 100 ? 0.1f : far (100 - v, 100));
        case Lane::retrigger: return v == 1 ? shade (0x40ff70, 0.1f) : v == 0 ? shade (red, 0.5f) : shade (0x40ff70, far (v, 6));
        default:              return shade (0x80d0ff, 0.12f + 0.88f * (float) v / 100.0f);
    }
}

OxiOneSurface::Colour OxiOneSurface::matrixColour (int column, int padRow) const
{
    const int t = column / 4;
    const bool chosen = line() == t;
    const auto& p = pattern();
    const auto& muted = p.tracks[(size_t) t].muted;
    if (padRow == rows - 1)
        return muted ? (chosen ? shade (red, 0.5f) : 0) : shade (white, chosen ? 1.0f : 0.25f);
    const int kind = padRow < 4 ? lanes[(size_t) t] : (padRow - 4) * 4 + column % 4;
    if (kind >= Lane::numKinds)
        return 0;
    if (padRow >= 4)
    {
        constexpr Colour own[Lane::numKinds] = { white, yellow, 0xff6fa0, orange, 0x50e6a0, 0x4f8dff, 0xa060ff, 0x8040ff, 0x40ff70, 0x80d0ff };
        return shade (own[kind], lanes[(size_t) t] == kind ? (chosen ? 1.0f : 0.6f) : 0.2f);
    }
    const auto& lane = p.matrix[(size_t) t].lanes[(size_t) kind];
    const int at = padRow * 4 + column % 4;
    if (chosen && isHeld (at))
        return white;
    const int first = kind == Lane::trigger ? p.tracks[(size_t) t].first() : lane.first(), length = kind == Lane::trigger ? p.tracks[(size_t) t].length() : lane.length();
    if (chosen && ((isDown (keyInit) && at == first) || (isDown (keyEnd) && at == first + length - 1)))
        return white;
    const auto c = laneColour (kind, laneValue (lane, kind, at));
    if (device.isRunning() && device.playingStep (selected(), t) >= 0 && project.lanesAt[(size_t) selected()][(size_t) t][(size_t) kind] == at)
        return kind == Lane::trigger && laneValue (lane, kind, at) == 0 ? shade (white, 0.4f) : kind == Lane::trigger ? shade (0x40ff70, 1.2f) : shade (c, 1.6f);
    return at >= first && at < first + length ? c : shade (c, 0.3f);
}

std::string OxiOneSurface::matrixHint (int column, int padRow) const
{
    constexpr const char* what[Lane::numKinds] = { "TRIGGER: which steps play", "NOTE: up or down from the track's own, in notes of the scale", "INTERVAL: added each time its step plays, so the tune climbs",
                                                   "PULSES: how long a step lasts", "VELOCITY", "OCTAVE", "GATE", "CHANCE that a trigger plays", "RETRIGGER: how many times it is struck within the step; 0 skips it",
                                                   "GLIDE of the CV sockets" };
    const auto name = "Track " + std::to_string (column / 4 + 1);
    if (padRow == rows - 1)
        return name + ", " + noteName (pattern().tracks[(size_t) (column / 4)].note) + ".  Click: choose it; right-click: its settings.  MUTE, COPY and PASTE, then a pad of it";
    const int kind = padRow < 4 ? lanes[(size_t) (column / 4)] : (padRow - 4) * 4 + column % 4;
    if (kind >= Lane::numKinds)
        return {};
    if (padRow >= 4)
        return name + ", " + what[kind] + (kind == Lane::trigger ? ".  Click: show it above" : ".  Click: show it above; again: over all the pads");
    const int at = padRow * 4 + column % 4;
    return name + ", step " + std::to_string (at + 1) + ", " + laneInfos[(size_t) kind].name + " " + laneText (kind, laneValue (pattern().matrix[(size_t) (column / 4)].lanes[(size_t) kind], kind, at))
         + (kind == Lane::trigger ? ".  Click: on or off; right-click: hold it, and the knobs set it" : ".  Click: hold it, and the knobs set it; right-click: hold more");
}

// The lane's: of the steps held, or of them all.
std::vector<OxiOneSurface::Knob> OxiOneSurface::matrixKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    const int kind = laneOn();
    const auto& of = laneInfos[(size_t) kind];
    const auto& lane = laneNow();
    const bool isTrigger = kind == Lane::trigger;
    const int at = firstHeld();
    const auto each = [self] (auto change) { return [self, change] (int by)
    {
        self->edit();
        auto& l = self->laneNow();
        for (int i = 0; i < laneSteps; ++i)
            if (self->isHeld (i) || ! self->anyHeld())
                change (l.steps[(size_t) i], by);
    }; };
    std::vector<Knob> all {
        { of.name, laneText (kind, laneValue (lane, kind, at)), each ([low = of.low, high = of.high] (Lane::Value& v, int by) { nudgeCell (v.value, by, low, high); }), {} },
        { "Prob", percent (lane.steps[(size_t) at].chance), each ([] (Lane::Value& v, int by) { nudgeCell (v.chance, by, 0, 100); }), {} },
    };
    if (menu == Menu::stepHeld)
        return all;
    const int division = isTrigger ? track().division + 1 : (int) lane.division, direction = isTrigger ? track().direction : lane.direction;
    all.push_back ({ "Div", division == 0 || kind == Lane::pulses ? "Same" : divisions[(size_t) std::min (division, numDivisions) - 1].name, [self, isTrigger] (int by)
                     {
                         self->edit();
                         isTrigger ? nudgeCell (self->track().division, by, 0, numDivisions - 1) : nudgeCell (self->laneNow().division, by, 0, numDivisions);
                     }, {} });
    all.push_back ({ "Dir", directionNames[std::min (direction, (int) Direction::count - 1)], [self, isTrigger] (int by)
                     { self->edit(); nudgeCell (isTrigger ? self->track().direction : self->laneNow().direction, by, 0, (int) Direction::count - 1); }, {} });
    return all;
}

// GEN writes the triggers, RANDOM the lane that is shown.
void OxiOneSurface::generateLane()
{
    const auto& was = generateFrom->matrix[(size_t) line()].lanes;
    if (menu == Menu::euclid)
    {
        const int length = std::min (euclidean.length, laneSteps);
        track().init = 0;
        track().end = (std::uint8_t) (length - 1);
        for (int i = 0; i < laneSteps; ++i)
            pattern().matrix[(size_t) line()].lanes[Lane::trigger].steps[(size_t) i].value = euclid (i, length, euclidean.pulses, euclidean.turned) != euclidean.inverted ? 1 : 0;
        return;
    }
    const auto& of = laneInfos[(size_t) laneOn()];
    for (int i = 0; i < laneSteps; ++i)
    {
        auto& v = laneNow().steps[(size_t) i];
        v = was[(size_t) laneOn()].steps[(size_t) i];
        if (laneOn() == Lane::trigger)
            v.value = luck (i, seed, 102) * 100.0f < (float) randomising.amount ? 1 : 0;
        else if (luck (i, seed, 101) * 100.0f < (float) randomising.amount)
            v.value = (std::int8_t) std::clamp (of.barFrom + of.barStep * (int) (luck (i, seed, 102) * (float) rows), of.low, of.high);
    }
}

// ---- Chords

// The chord pads: two columns of types, one of voicings, one of how far it is spread; and along the top the player's own.
void OxiOneSurface::pressChordPad (int column, int padRow, bool held)
{
    auto c = handChord();
    if (column < 12)
    {
        auto& kept = project.keptChords[(size_t) column];
        if (held)
        {
            kept = Project::kept (c, lastNote);
            say ("KEPT " + noteName (lastNote) + " " + chordTypes[(size_t) c.type].name);
            return edited();
        }
        if (kept == 0)
            return say ("FREE SLOT!");
        project.handChord = Chord::from (kept & 0xffffffff).packed();
        const int root = Project::rootOf (kept);
        endKey();
        playedNote = lastNote = root;
        playedRow = 0;
        playedSequencer = selected();
        project.actions.push ({ Action::noteOn, (std::uint8_t) playedSequencer, 0, (std::uint8_t) root, (std::uint8_t) keyVelocity });
        return;
    }
    if (column <= 13)
        c.type = bank * chordBank + (column - 12) * rows + padRow;
    else if (column == 14 && padRow < Chord::numVoicings)
        c.voicing = padRow;
    else if (column == 15 && padRow == 0)
        bank = 1 - bank;
    else if (column == 15)
    {
        const int wanted = std::min (rows - padRow, Chord::mostSpread);
        c.spread = c.spread == wanted ? 0 : wanted; // the same pad again: none
    }
    project.handChord = c.packed();
    say (std::string (chordTypes[(size_t) c.type].name) + " " + voicingNames[c.voicing] + " +" + std::to_string (c.spread));
    edited();
}

OxiOneSurface::Colour OxiOneSurface::chordPadColour (int column, int padRow) const
{
    const auto c = handChord();
    if (column < 12)
        return project.keptChords[(size_t) column] != 0 ? orange : shade (orange, 0.10f);
    if (column <= 13)
    {
        const int type = bank * chordBank + (column - 12) * rows + padRow;
        return type == c.type ? white : shade (bank == 0 ? 0xa060ff : 0xff50c0, 0.35f);
    }
    if (column == 14)
        return padRow >= Chord::numVoicings ? 0 : padRow == c.voicing ? white : shade (0x50e6a0, 0.35f);
    if (padRow == 0)
        return bank == 0 ? 0xa060ff : 0xff50c0;
    return rows - padRow <= c.spread ? (Colour) 0x35d6e6 : padRow == 1 ? 0 : shade (0x35d6e6, 0.15f);
}

std::string OxiOneSurface::chordPadHint (int column, int padRow) const
{
    if (column < 12)
    {
        const auto kept = project.keptChords[(size_t) column].get();
        return kept == 0 ? "A place for a chord of your own.  Right-click: keep the last one played here"
                         : "Your chord " + noteName (Project::rootOf (kept)) + " " + chordTypes[(size_t) Chord::from (kept & 0xffffffff).type].name + ".  Click: play it.  Right-click: keep the last one played here instead";
    }
    if (column <= 13)
        return std::string ("CHORD: ") + chordTypes[(size_t) (bank * chordBank + (column - 12) * rows + padRow)].name + (bank == 0 ? ", of notes of the scale" : ", whatever the scale");
    if (column == 14)
        return padRow < Chord::numVoicings ? std::string ("VOICING: ") + voicingNames[padRow] : std::string();
    if (padRow == 0)
        return "CHORDS: those of the scale, or by their names";
    return "SPREAD: its lowest notes again, higher up. Now " + std::to_string (handChord().spread);
}

// The keyboard as printed under the pads: a semitone a column, an octave a row.
void OxiOneSurface::playKey (int column, int padRow)
{
    if (column == 12 && ! isChords() && playedNote < 0)
    {
        project.roll = (std::uint8_t) (project.roll == padRow + 1 ? 0 : padRow + 1);
        say (project.roll ? std::string ("ROLL ") + rollRates[(size_t) padRow].name : "ROLL OFF");
    }
    if (column >= 12)
        return;
    if (isChords())
        padRow = std::max (1, padRow);
    const int note = std::clamp ((keyOctave + rows - 1 - padRow) * 12 + column, 0, 127);
    if (note == playedNote)
        return;
    endKey();
    playedNote = lastNote = note;
    playedRow = line();
    playedSequencer = selected();
    if (project.recording || project.stepRecording)
        edit();
    project.actions.push ({ Action::noteOn, (std::uint8_t) playedSequencer, (std::uint8_t) playedRow, (std::uint8_t) note, (std::uint8_t) keyVelocity });
}

void OxiOneSurface::endKey()
{
    if (playedNote >= 0)
        project.actions.push ({ Action::noteOff, (std::uint8_t) playedSequencer, (std::uint8_t) playedRow, (std::uint8_t) playedNote, 0 });
    playedNote = -1;
}

void OxiOneSurface::pressSlot (int column, int s)
{
    const bool shifted = isDown (keyShift);
    letGo (keyShift);
    auto& place = project.saved[(size_t) s][(size_t) column];
    if (isDown (keyCopy))
    {
        copiedPattern = place != nullptr ? std::make_unique<Pattern> (*place) : nullptr;
        copiedSteps.clear();
        say (place != nullptr ? "COPIED" : "EMPTY");
        letGo (keyCopy);
    }
    else if (isDown (keyPaste))
    {
        if (copiedPattern != nullptr)
            place = std::make_unique<Pattern> (*copiedPattern);
        letGo (keyPaste);
        project.refreshSong();
        edited();
    }
    else if (view == View::load)
        load (s, column);
    else if (shifted)
    {
        place = nullptr;
        project.refreshSong();
        say ("CLEARED " + std::to_string (column + 1));
        edited();
    }
    else
        save (s, column);
}

void OxiOneSurface::load (int s, int slot)
{
    if (! isSwappable (s))
        return;
    if (! project.inSong (s))
        remember (s);
    const auto& from = project.saved[(size_t) s][(size_t) slot];
    auto fresh = from != nullptr ? std::make_unique<Pattern> (*from) : std::make_unique<Pattern>();
    if (from == nullptr) // an empty one keeps where the notes go
    {
        const auto& now = pattern (s);
        fresh->mode = now.mode.get();
        fresh->scale = now.scale.get();
        fresh->root = now.root.get();
        for (size_t r = 0; r < numRows; ++r)
        {
            fresh->tracks[r].channel = now.tracks[r].channel.get();
            fresh->tracks[r].note = now.tracks[r].note.get();
        }
    }
    project.slot[(size_t) s] = (std::uint8_t) slot;
    project.selected = (std::uint8_t) s;
    if (device.isRunning())
        project.playing.launch ((size_t) s, std::move (fresh));
    else
        project.playing.put ((size_t) s, std::move (fresh));
    settle();
    heldLow = heldHigh = 0;
    say (sequencerName (s) + " PATTERN " + std::to_string (slot + 1));
    edited();
}

void OxiOneSurface::save (int s, int slot)
{
    project.saved[(size_t) s][(size_t) slot] = copyOf (s);
    project.slot[(size_t) s] = (std::uint8_t) slot;
    project.refreshSong();
    say ("SAVED " + sequencerName (s) + " IN " + std::to_string (slot + 1));
    edited();
}

void OxiOneSurface::pressSocket (int column, int s)
{
    socket = column;
    auto& from = column < numCvs ? project.cvs[(size_t) column].sequencer : project.gates[(size_t) (column - numCvs)].sequencer;
    from = (std::uint8_t) (from == s + 1 ? 0 : s + 1);
    menu = Menu::socket;
    edited();
}

// ---- Stages

// The four rows at the top are the triggers, or the stages; two are a DOMINO's notes; the last two a keyboard of the scale's
// notes, an octave apart.
OxiOneSurface::Place OxiOneSurface::placeOf (int column, int padRow) const
{
    if (padRow < 4)
        return { 0, padRow * columns + column };
    if (padRow < 6)
        return isDomino() ? Place { 1, (padRow - 4) * columns + column } : Place {};
    return { -1, 0, std::clamp (scale().note (baseDegree() + column + (rows - 1 - padRow) * scale().degrees()), 0, 127) };
}

void OxiOneSurface::pressStage (int column, int padRow, bool held)
{
    const auto to = placeOf (column, padRow);
    if (to.note >= 0)
    {
        lastNote = to.note;
        const bool hasNotes = isSaga() || line() == 1;
        if (anyHeld() && hasNotes)
        {
            auto& p = edit();
            const int most = std::min<int> (p.voices, p.mostNotes());
            const bool replaces = std::exchange (firstKey, false) || most == 1;
            for (int i = 0; i < maxSteps; ++i)
                if (isHeld (i))
                {
                    auto& s = step (i);
                    s.notes = replaces ? Notes::only (to.note) : Notes::has (s.notes, to.note) && Notes::count (s.notes) > 1 ? Notes::without (s.notes, to.note) : Notes::with (s.notes, to.note, most);
                }
        }
        endKey(); // it is heard as well
        playedNote = to.note;
        playedRow = 0;
        playedSequencer = selected();
        project.actions.push ({ Action::noteOn, (std::uint8_t) playedSequencer, 0, (std::uint8_t) to.note, (std::uint8_t) keyVelocity });
        return;
    }
    if (to.layer < 0)
        return;
    if (to.layer != line())
        heldLow = heldHigh = 0;
    project.selectedRow = (std::uint8_t) to.layer;
    const int at = to.at;
    if (isDown (keyInit) || isDown (keyEnd))
        return setEnds (at);
    if (isDown (keyCopy)) { copyFrom (at); letGo (keyCopy); return; }
    if (isDown (keyPaste)) { pasteTo (at); letGo (keyPaste); return; }
    if (held)
    {
        hold (at, ! isHeld (at));
        firstKey = true;
        if (! anyHeld())
            menu = Menu::none;
        else if (menu != Menu::stepHeld)
            open (Menu::stepHeld);
        return;
    }
    edit();
    auto& s = step (at);
    if (isDown (keyMute))
        return s.changeSound ([] (Sound& w) { w.muted = ! w.muted; });
    if (isSaga() && at >= track().first() + track().length()) // past its end: this many stages
    {
        track().end = (std::uint8_t) at;
        return say (std::to_string (track().length()) + " STAGES");
    }
    if (s.isOn())
    {
        const int lasts = s.getSound().duration;
        s = Step();
        if (isSaga()) // it goes on lasting as long, as a rest
            s.changeSound ([lasts] (Sound& w) { w.duration = lasts; });
        hold (at, false);
        return;
    }
    s.notes = Notes::only (lastNote);
    if (isDown (keyFlow))
        s.changeSound ([] (Sound& w) { w.trig = when::flow; });
}

// VEL and GATE are of a DOMINO's notes, REPT of its triggers.
void OxiOneSurface::chooseLayer (int knob)
{
    if (isDomino() && menu == Menu::none && hasHomeKnobs() && ! anyHeld() && ! isDown (keyShift) && knob != 1)
        project.selectedRow = knob == 3 ? 0 : 1;
}

OxiOneSurface::Colour OxiOneSurface::stageColour (int column, int padRow) const
{
    const auto to = placeOf (column, padRow);
    const auto own = sequencerColour (selected());
    if (to.note >= 0)
    {
        if (anyHeld() ? Notes::has (step (firstHeld()).notes, to.note) && (isSaga() || line() == 1) : to.note == playedNote)
            return white;
        if (Notes::has (notesNow(), to.note))
            return shade (0x40ff70, 0.8f);
        return (to.note - pattern().root) % 12 == 0 ? own : shade (own, 0.3f);
    }
    if (to.layer < 0)
        return 0;
    const auto& t = pattern().tracks[(size_t) to.layer];
    const auto& s = pattern().steps[(size_t) to.layer][(size_t) to.at];
    const auto sound = s.getSound();
    const bool inside = to.at >= t.first() && to.at < t.first() + t.length(), playing = device.isRunning() && device.playingStep (selected(), to.layer) == to.at;
    const bool isLayer = to.layer == line();
    if (isLayer && (isHeld (to.at) || (isDown (keyInit) && to.at == t.first()) || (isDown (keyEnd) && to.at == t.first() + t.length() - 1)))
        return white;
    const Colour empty = isSaga() ? 0x5c0a18 : to.layer == 0 ? mutedPurple : shade (own, 0.16f);
    const auto c = ! s.isOn() ? empty : sound.muted ? 0x4a4a58 : shade (isSaga() ? 0xff6fb0 : own, 0.55f + 0.45f * (float) sound.velocity / 127.0f);
    return playing ? (s.isOn() ? shade (c, 1.6f) : shade (white, 0.45f)) : inside ? c : s.isOn() ? shade (c, 0.3f) : 0;
}

std::string OxiOneSurface::stageHint (int column, int padRow) const
{
    const auto to = placeOf (column, padRow);
    if (to.note >= 0)
        return noteName (to.note) + ": the note of the next pad pressed.  With pads held (right-click): theirs; more keys make a chord";
    if (to.layer < 0)
        return {};
    const auto& s = pattern().steps[(size_t) to.layer][(size_t) to.at];
    const auto w = s.getSound();
    std::string text = std::string (isSaga() ? "Stage " : to.layer == 0 ? "Trigger " : "Note ") + std::to_string (to.at + 1);
    if (isSaga())
        text += ", " + std::to_string (w.duration) + (w.duration == 1 ? " step" : " steps");
    if (s.isOn() && (isSaga() || to.layer == 1))
        for (int i = 0; i < Notes::count (s.notes); ++i)
            text += (i == 0 ? ": " : " ") + noteName (Notes::at (s.notes, i));
    else if (s.isOn())
        text += ": plays " + whenText (w.trig) + (w.repeats > 1 ? ", " + std::to_string (w.repeats) + " times" : "");
    return text + (isSaga() ? ".  Click: a note or a rest; past the last: that many stages; right-click: hold it, and the keys below and the knobs set it"
                   : to.layer == 0 ? ".  Click: on or off. Each one, and each repeat, moves the notes below on by one; right-click: hold it"
                                   : ".  Click: on or off; right-click: hold it, and the keys below and the knobs set it");
}

std::uint64_t OxiOneSurface::notesNow() const
{
    const int layer = isDomino() ? 1 : line(), now = device.isRunning() && ! isPlayer() ? device.playingStep (selected(), layer) : -1;
    return now >= 0 ? pattern().steps[(size_t) layer][(size_t) now].notes.get() : 0;
}

// ---- A MIDI file

OxiOneSurface::Colour OxiOneSurface::clipColour (int column, int padRow) const
{
    const auto own = sequencerColour (selected());
    const auto* clip = pattern().clip.get();
    const int at = padRow * columns + column, from = at * 6;
    if (clip == nullptr || padRow >= clip->bars)
        return 0;
    const bool playing = device.isRunning() && device.playingStep (selected(), 0) == at;
    float level = 0.07f;
    for (const auto& n : clip->notes)
        if (n.at >= from && n.at < from + 6)
        {
            level = 1.0f;
            break;
        }
        else if (n.at < from && n.at + n.length > from)
            level = 0.3f;
    return playing ? shade (level == 1.0f ? own : white, level == 1.0f ? 1.6f : 0.4f) : shade (own, level);
}

std::string OxiOneSurface::clipHint() const
{
    const auto* clip = pattern().clip.get();
    return clip == nullptr ? "No MIDI file yet.  SHIFT and PERFORM, then push the first knob: choose one"
                           : clip->name + ": " + std::to_string (clip->bars) + (clip->bars == 1 ? " bar, " : " bars, ") + std::to_string (clip->notes.size()) + " notes, a row for each bar.  SHIFT and PERFORM: another file";
}

void OxiOneSurface::takeClip (int s, std::shared_ptr<const Clip> clip)
{
    const std::lock_guard guard (project.lock);
    if (clip == nullptr)
        return say ("NO NOTES IN IT");
    if (! isSwappable (s))
        return;
    gestureSaved = false;
    select (s);
    edit();
    auto fresh = copyOf (s);
    if (fresh->getMode() == Mode::domino)
        convert::fromDomino (*fresh);
    fresh->mode = (std::uint8_t) Mode::player;
    const auto bars = clip->bars;
    fresh->clip = std::move (clip);
    project.playing.put ((size_t) s, std::move (fresh));
    project.selectedRow = 0;
    heldLow = heldHigh = 0;
    menu = Menu::none;
    view = View::steps;
    say (std::to_string (bars) + (bars == 1 ? " BAR" : " BARS"));
}

// ---- The song

template <typename F> void OxiOneSurface::changeSong (F&& f)
{
    if (! std::exchange (gestureSaved, true))
    {
        past.push_back ({ 0, nullptr, std::make_unique<Song> (project.song()) });
        if (past.size() > 15)
            past.erase (past.begin());
        future.clear();
    }
    f (project.song());
    project.refreshSong();
    edited();
}

bool OxiOneSurface::isSwappable (int s)
{
    if (project.inSong (s))
        say ("THE SONG PLAYS IT");
    return ! project.inSong (s);
}

void OxiOneSurface::armSong()
{
    if (! project.songIsArmed && project.song().isEmpty())
        return say ("THE SONG IS EMPTY");
    project.songIsArmed = ! project.songIsArmed;
    project.refreshSong();
    say (project.songIsArmed ? "SONG " + std::to_string (project.songOn + 1) + " ON" : "SONG OFF");
    edited();
}

// While the song plays, a pad starts its slot (after SHIFT, the whole column). Else it chooses the slot to set, and pressed
// again puts there the pattern its sequencer has now, or takes it out.
void OxiOneSurface::pressSong (int column, int s, bool held)
{
    const int at = songPage * columns + column;
    const bool shifted = isDown (keyShift);
    letGo (keyShift);
    if (project.songIsArmed && device.isRunning() && ! held)
    {
        for (int i = 0; i < numSequencers; ++i)
            if (i == s || shifted)
                project.actions.push ({ Action::playSlot, (std::uint8_t) i, 0, (std::uint8_t) at, 0 });
        return;
    }
    const bool again = s == selected() && at == songColumn;
    select (s);
    songColumn = at;
    if (isDown (keyCopy))
    {
        copiedSlot = std::make_unique<SongSlot> (slotNow());
        letGo (keyCopy);
        return say ("SLOT COPIED");
    }
    if (isDown (keyPaste))
    {
        letGo (keyPaste);
        if (copiedSlot == nullptr)
            return say ("NOTHING COPIED");
        return changeSong ([this] (Song&) { slotNow() = *copiedSlot; });
    }
    const auto put = [this] (Song& song, int lane)
    {
        const int n = project.slot[(size_t) lane];
        if (project.saved[(size_t) lane][(size_t) n] != nullptr)
            song.lanes[(size_t) lane][(size_t) songColumn].pattern = n + 1;
        return project.saved[(size_t) lane][(size_t) n] != nullptr;
    };
    if (shifted)
        return changeSong ([&] (Song& song)
        {
            int count = 0;
            for (int i = 0; i < numSequencers; ++i)
                count += put (song, i) ? 1 : 0;
            say (count == 0 ? "SAVE PATTERNS FIRST" : "SLOT " + std::to_string (at + 1) + " OF " + std::to_string (count));
        });
    if (again && ! held)
        changeSong ([&] (Song& song)
        {
            if (slotNow().isThere())
                slotNow() = {};
            else if (! put (song, s))
                say ("SAVE A PATTERN FIRST");
        });
}

void OxiOneSurface::pressSongPattern (int column, int s)
{
    select (s);
    if (project.saved[(size_t) s][(size_t) column] == nullptr)
        return say ("EMPTY");
    changeSong ([&] (Song&) { slotNow().pattern = slotNow().pattern == column + 1 ? SongSlot::empty : column + 1; });
}

void OxiOneSurface::moveSlot (int by)
{
    if (songColumn + by < 0 || songColumn + by >= songColumns)
        return;
    changeSong ([&] (Song& song) { auto& lane = song.lanes[(size_t) selected()]; std::swap (lane[(size_t) songColumn], lane[(size_t) (songColumn + by)]); });
    songColumn += by;
    songPage = songColumn / columns;
}

std::vector<OxiOneSurface::Knob> OxiOneSurface::songKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    const auto& s = slotNow();
    const auto on = [self] (int SongSlot::* what, int low, int high) { return [self, what, low, high] (int by) { self->changeSong ([&] (Song&) { auto& v = self->slotNow().*what; v = std::clamp (v + by, low, high); }); }; };
    const int master = project.song().master;
    return {
        { "Next", nextNames[s.then], on (&SongSlot::then, 0, SongSlot::numNexts - 1), {} },
        { "PrCh", s.program == 0 ? "Off" : std::to_string (s.program), on (&SongSlot::program, 0, 128), {} },
        { "Mastr", master == 0 ? "Off" : std::to_string (master), [self] (int by) { self->changeSong ([&] (Song& song) { song.master = std::clamp (song.master + by, 0, numSequencers); }); }, {} },
        { "Rept", s.repeats == 0 ? "Inf" : std::to_string (s.repeats), on (&SongSlot::repeats, 0, SongSlot::mostRepeats), {} },
        { "Song", std::to_string (project.songOn + 1), [self] (int by)
          {
              self->project.songOn = std::clamp (self->project.songOn + by, 0, numSongs - 1);
              self->past.clear();
              self->future.clear(); // they are of the other one
              self->project.refreshSong();
              self->edited();
          }, {} },
        { "Bank", s.bank == 0 ? "Off" : std::to_string (s.bank), on (&SongSlot::bank, 0, 128), {} },
        { "Slot", std::to_string (songColumn + 1), [self] (int by) { self->songColumn = std::clamp (self->songColumn + by, 0, songColumns - 1); self->songPage = self->songColumn / columns; }, {} },
        { "Patt", s.pattern == SongSlot::empty ? "-" : s.pattern == SongSlot::blank ? "Rest" : std::to_string (s.pattern), on (&SongSlot::pattern, 0, SongSlot::blank), {} },
    };
}

OxiOneSurface::Colour OxiOneSurface::songColour (int column, int s) const
{
    const auto c = sequencerColour (s);
    const auto& song = project.songs[(size_t) project.songOn];
    if (view == View::songPatterns)
    {
        const bool has = project.saved[(size_t) s][(size_t) column] != nullptr;
        return song.lanes[(size_t) s][(size_t) songColumn].pattern == column + 1 ? red : shade (c, has ? 0.7f : 0.06f);
    }
    const int at = songPage * columns + column;
    const auto& slot = song.lanes[(size_t) s][(size_t) at];
    if (project.columnOn[(size_t) s] == at)
        return slot.pattern == SongSlot::blank || ! slot.isThere() ? white : shade (c, 1.5f);
    if (project.columnNext[(size_t) s] == at)
        return yellow;
    const bool chosen = s == selected() && at == songColumn;
    if (! slot.isThere())
        return chosen ? shade (white, 0.45f) : at == songColumn ? shade (white, 0.10f) : 0;
    return chosen ? shade (c, 1.3f) : slot.pattern == SongSlot::blank ? shade (white, 0.6f) : shade (c, 0.5f);
}

std::string OxiOneSurface::songHint (int column, int s) const
{
    if (view == View::songPatterns)
        return "Slot " + std::to_string (songColumn + 1) + " of " + sequencerName (s) + ": pattern " + std::to_string (column + 1) + (project.saved[(size_t) s][(size_t) column] ? "" : " (empty)") + ".  PAGE: back to the song";
    const int at = songPage * columns + column;
    const auto& slot = project.songs[(size_t) project.songOn].lanes[(size_t) s][(size_t) at];
    const std::string text = sequencerName (s) + ", slot " + std::to_string (at + 1) + ": "
                           + (! slot.isThere() ? std::string ("empty, passed over") : slot.pattern == SongSlot::blank ? std::string ("silence") : "pattern " + std::to_string (slot.pattern))
                           + (! slot.isThere() ? "" : slot.repeats == 0 ? ", for ever" : ", " + std::to_string (slot.repeats) + (slot.repeats == 1 ? " time" : " times"));
    return text + (project.songIsArmed && device.isRunning() ? ".  Click: play it next; SHIFT first: the whole column; right-click: set it"
                                                             : ".  Click: choose it; again: this sequencer's pattern, or none; SHIFT first: all eight; PAGE: another pattern");
}

// ---- Loops

void OxiOneSurface::toggleLoop()
{
    letGo (keyInit);
    letGo (keyEnd);
    menu = Menu::none;
    if (loopNow().isOn)
    {
        loopNow().isOn = 0;
        view = View::steps;
        return say ("LOOP OFF");
    }
    if (! pattern().canLoop())
        return say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
    view = View::loop;
    loopFrom = -1;
    say ("FIRST AND LAST STEP");
}

// The first press is where it begins, the next where it ends.
void OxiOneSurface::pressLoop (int column, int padRow)
{
    if (pattern().rows() > 1)
    {
        if (row() != rows - 1 - padRow)
            loopFrom = -1;
        project.selectedRow = (std::uint8_t) (rows - 1 - padRow);
    }
    const int at = stepOf (column);
    auto& loop = loopNow();
    const int from = loopFrom < 0 ? at : loopFrom;
    loop.first = (std::uint8_t) std::min (from, at);
    loop.length = (std::uint8_t) (std::abs (from - at) + 1);
    loop.isOn = 1;
    loopFrom = loopFrom < 0 ? at : -1;
    say ("LOOP " + std::to_string (loop.first + 1) + " TO " + std::to_string (loop.first + loop.length));
}

OxiOneSurface::Colour OxiOneSurface::loopColour (int column, int padRow) const
{
    const auto c = isTune() ? tuneColour (column, padRow) : stepColour (column, padRow);
    const int at = stepOf (column), on = pattern().rows() > 1 ? rows - 1 - padRow : 0;
    const auto& loop = project.loops[(size_t) selected()][(size_t) on];
    if (! loop.isOn)
        return shade (c, 0.5f);
    return at < loop.first || at >= loop.first + loop.length ? shade (c, 0.25f) : c == 0 || padRow == rows - 1 ? shade (yellow, 0.5f) : c;
}

std::vector<OxiOneSurface::Knob> OxiOneSurface::loopKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    const auto& l = loopNow();
    return {
        { "Len", std::to_string (l.length), [self] (int by) { auto& loop = self->loopNow(); loop.length = (std::uint8_t) std::clamp (by > 0 ? loop.length * 2 : loop.length / 2, 1, maxSteps); }, {} },
        { "Pos", std::to_string (l.first + 1), [self] (int by) { nudgeCell (self->loopNow().first, by, 0, maxSteps - 1); }, {} },
        { "Rate", l.rate == 0 ? "Same" : divisions[std::min<size_t> (l.rate - 1u, numDivisions - 1)].name, [self] (int by) { nudgeCell (self->loopNow().rate, by, 0, numDivisions); }, {} },
        { "Loop", l.isOn ? "On" : "Off", [self] (int by) { self->loopNow().isOn = by > 0 ? 1 : 0; }, {} },
    };
}

// ---- Performing: a row for each sequencer

void OxiOneSurface::pressPerform (int column, int s)
{
    const auto mode = pattern (s).getMode();
    const bool shifted = isDown (keyShift);
    letGo (keyShift);
    const auto fill = [&] (int level) { auto& f = project.fill[(size_t) s]; f = (std::uint8_t) (f == level ? 0 : level); };
    const int numTracks = mode == Mode::multitrack ? numRows : mode == Mode::matriceal ? numMatrixTracks : 0;
    if (column < numTracks)
    {
        auto& muted = pattern (s).tracks[(size_t) column].muted;
        muted = muted ? 0 : 1;
        return edited();
    }
    if (mode == Mode::matriceal)
        return fill (column - 3);
    if (mode == Mode::multitrack && column < 12)
        return fill ((column - 7) * 3);
    if (mode == Mode::multitrack) // the last few steps over and over
    {
        const int length = 16 - column;
        const bool wasOn = project.loops[(size_t) s][0].isOn && project.loops[(size_t) s][0].length == length;
        for (int r = 0; r < numRows; ++r)
        {
            auto& loop = project.loops[(size_t) s][(size_t) r];
            const int at = device.isRunning() ? device.playingStep (s, r) : -1, first = pattern (s).tracks[(size_t) r].first();
            if (! loop.isOn)
                loop.first = (std::uint8_t) std::clamp (at - length + 1, first, maxSteps - 1);
            loop.length = (std::uint8_t) length;
            loop.rate = 0;
            loop.isOn = wasOn ? 0 : 1;
        }
        return;
    }
    if (column == 0)
        return device.setMuted (s, ! device.isMuted (s));
    if (shifted)
        project.turned[(size_t) s] = (std::int8_t) (column - 8);
    else
        device.setTranspose (s, column - 8);
}

OxiOneSurface::Colour OxiOneSurface::performColour (int column, int s) const
{
    const auto c = sequencerColour (s);
    const auto mode = pattern (s).getMode();
    const int numTracks = mode == Mode::multitrack ? numRows : mode == Mode::matriceal ? numMatrixTracks : 0;
    if (column < numTracks)
        return pattern (s).tracks[(size_t) column].muted ? mutedPurple : shade (c, device.isMuted (s) ? 0.2f : 0.8f);
    if (mode == Mode::matriceal || (mode == Mode::multitrack && column < 12))
        return project.fill[(size_t) s] == (mode == Mode::matriceal ? column - 3 : (column - 7) * 3) ? 0xc060ff : 0x30124c;
    if (mode == Mode::multitrack)
        return project.loops[(size_t) s][0].isOn && project.loops[(size_t) s][0].length == 16 - column ? yellow : shade (yellow, 0.2f);
    if (column == 0)
        return device.isMuted (s) ? mutedPurple : c;
    const int by = column - 8;
    if (by == 0)
        return device.transposeOf (s) == 0 ? white : shade (white, 0.4f);
    if (by == device.transposeOf (s))
        return shade (c, 1.3f);
    return by == project.turned[(size_t) s] ? yellow : shade (c, 0.14f);
}

std::string OxiOneSurface::performHint (int column, int s) const
{
    const auto mode = pattern (s).getMode();
    const auto name = sequencerName (s) + ": ";
    if (column < (mode == Mode::multitrack ? numRows : mode == Mode::matriceal ? numMatrixTracks : 0))
        return name + "mutes track " + std::to_string (column + 1);
    if (mode == Mode::matriceal || (mode == Mode::multitrack && column < 12))
        return name + "a fill, denser to the right.  Click again: off";
    if (mode == Mode::multitrack)
        return name + "the last " + std::to_string (16 - column) + (column == 15 ? " step" : " steps") + " over and over.  Click again: on where it would have been";
    if (column == 0)
        return name + "mutes it";
    return name + "transposed by " + signedText (column - 8) + ", within its scale.  SHIFT first: its steps turned by " + signedText (column - 8);
}

std::vector<OxiOneSurface::Knob> OxiOneSurface::transposeKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    std::vector<Knob> all;
    for (int i = 0; i < numSequencers; ++i)
        all.push_back ({ sequencerName (i), signedText (device.transposeOf (i)), [self, i] (int by) { self->device.setTranspose (i, std::clamp (self->device.transposeOf (i) + by, -24, 24)); }, {} });
    return all;
}

// ---- Snapshots

void OxiOneSurface::takeSnapshot()
{
    letGo (keyLoad);
    down[(size_t) keyLoad] = false;
    view = View::steps;
    menu = Menu::none;
    snapshot = std::make_unique<Snapshot>();
    for (size_t s = 0; s < numSequencers; ++s)
    {
        snapshot->patterns[s] = std::make_unique<Pattern> (project.playing.edited (s));
        snapshot->slots[s] = project.slot[s];
    }
    say ("SNAPSHOT TAKEN");
}

void OxiOneSurface::endSnapshot (bool goesBack)
{
    const auto was = std::move (snapshot);
    if (! goesBack)
        return say ("CHANGES KEPT");
    for (size_t s = 0; s < numSequencers; ++s)
    {
        project.playing.put (s, std::move (was->patterns[s]));
        project.slot[s] = was->slots[s];
    }
    past.clear();
    future.clear();
    heldLow = heldHigh = 0;
    settle();
    say ("AS IT WAS");
    edited();
}

// ---- Keys

void OxiOneSurface::keyDown (Key k, bool held, double seconds)
{
    const std::lock_guard guard (project.lock);
    gestureSaved = false;
    lastKnob = -1;
    const bool shifted = isDown (keyShift) && k != keyShift;
    down[(size_t) k] = true;
    if (shifted)
        letGo (keyShift);

    // Two keys together: INIT and END a loop, LOAD (held with the right button) and SAVE a snapshot.
    if (! shifted && ((k == keyInit && isDown (keyEnd)) || (k == keyEnd && isDown (keyInit))))
        return toggleLoop();
    if (! shifted && k == keySave && isDown (keyLoad))
        return takeSnapshot();
    if (snapshot != nullptr && k == keyLoad)
        return endSnapshot (! shifted);

    if (k >= keySeq1)
        return pressSequencer (k - keySeq1, shifted);
    if ((held || staysDown (k)) && ! shifted)
    {
        const bool now = ! latched[(size_t) k];
        if (isUsedUp (k) || k == keyMute) // one of these at a time
            for (Key other : { keyInit, keyEnd, keyCopy, keyPaste, keyMute })
                letGo (other);
        latched[(size_t) k] = now;
        if (staysDown (k))
        {
            if (k == keyFlow)
                project.flowHeld = now ? 1 : 0;
            down[(size_t) k] = false;
            return;
        }
    }

    switch (k)
    {
        case keyBack:
            if (shifted)
            {
                open (Menu::config);
                break;
            }
            if (menu == Menu::none && std::exchange (view, View::steps) == View::steps) // out of everything already: what was played with, too
                project.letGo();
            menu = Menu::none;
            heldLow = heldHigh = 0;
            wantedMode = -1;
            latched.fill (false);
            project.flowHeld = 0;
            break;
        case keyKeyboard:
            if (shifted)
            {
                previews = ! previews;
                say (previews ? "PREVIEW ON" : "PREVIEW OFF");
            }
            else
                turnTo (View::keys);
            break;
        case keyLoad: shifted ? load (selected(), project.slot[(size_t) selected()]) : turnTo (View::load); break;
        case keySave:
            if (shifted)
            {
                for (int s = 0; s < numSequencers; ++s)
                    save (s, project.slot[(size_t) s]);
                say ("ALL EIGHT SAVED");
            }
            else
                turnTo (View::save);
            break;
        case keyCopy:  duplicate(); break;  // with SHIFT, like the next three
        case keyPaste: clearLine(); break;
        case keyInit:
        case keyEnd:
            edit();
            lead().division = (std::uint8_t) divisionTimes (lead().division, k == keyInit);
            say (std::string ("DIVISION ") + divisions[lead().division].name);
            break;
        case keyUndo:  undo (shifted); break;
        case keyPage:
            if (shifted)
                stretch (true);
            else if (view == View::song || view == View::songPatterns) // which pattern the slot plays, and back
                view = view == View::song ? View::songPatterns : View::song;
            else if (view == View::mods && menu == Menu::none) // the lane's settings, two pages of them, and back
                open (Menu::modLane);
            else if (menu == Menu::modLane && menuPage == 1)
                menu = Menu::none;
            else
                ++menuPage;
            break;
        case keyLfo:
            if (shifted)
                stretch (false);
            else
                open (Menu::lfo);
            break;
        case keyTrack:
            if (shifted)
            {
                follows = ! follows;
                say (follows ? "FOLLOW ON" : "FOLLOW OFF");
            }
            else
                open (Menu::track);
            break;
        case keyStep:
            if (isPlayer())
                say ("NOTHING TO SET");
            else if (! shifted)
                open (Menu::stepsAll);
            else if (! isChords())
                say ("FOR CHORD MODE");
            else
            {
                menu = Menu::none;
                open (Menu::stepsAll);
                menuPage = 3;
            }
            break;
        case key16: case key32: case key48: case key64: pressPage (k - key16, shifted); break;
        case keyStop:
            if (shifted) // what it follows is among the settings
            {
                open (Menu::config);
                break;
            }
            project.actions.push ({ Action::allOff });
            device.stop();
            break;
        case keyRec:
            if (shifted)
                open (Menu::recording);
            else if (held)
            {
                letGo (keyRec);
                if (! pattern().isRecordable())
                    return say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
                project.stepRecording = project.stepRecording ? 0 : 1;
                project.recording = 0;
                project.recordStep = track().first();
                if (project.stepRecording)
                    view = View::keys;
                say (project.stepRecording ? "STEP RECORDING" : "STEP REC OFF");
            }
            else
            {
                project.recording = project.recording || project.stepRecording ? 0 : 1;
                project.stepRecording = 0;
            }
            break;
        case keyPlay:  shifted ? tapTempo (seconds) : device.pressPlay(); break;
        case keyMute:  open (Menu::nudge); break; // SHIFT
        case keyGen:
            if (shifted)
                turnTo (View::sockets);
            else if (hasStages() || isPlayer())
                say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
            else
            {
                view = View::steps;
                generateFor = -1;
                open (Menu::euclid);
            }
            break;
        case keyPerf:     shifted ? open (Menu::file) : turnTo (View::perform); break;
        case keyArranger: shifted ? armSong() : turnTo (View::song); break;
        case keyArp:
            if (shifted)
            {
                project.latch = project.latch ? 0 : 1;
                say (project.latch ? "HOLD ON" : "HOLD OFF");
                break;
            }
            if (! arpIsOfSteps())
                view = View::keys;
            open (Menu::arp);
            break;
        case keyMod:
            if (shifted)
                open (Menu::inputs);
            else
                turnTo (View::mods);
            heldLow = heldHigh = 0;
            break;
        case keyRandom:
            if (view == View::mods && shifted)
            {
                randomMod();
                break;
            }
            if (shifted && (hasStages() || isPlayer()))
            {
                say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
                break;
            }
            view = View::steps;
            generateFor = -1;
            open (shifted ? Menu::randomise : Menu::wander);
            break;
        case keyFlow:     open (Menu::groove); break; // SHIFT
        default: break;
    }
}

void OxiOneSurface::keyUp (Key k)
{
    const std::lock_guard guard (project.lock);
    down[(size_t) k] = false;
}

void OxiOneSurface::select (int s)
{
    if (s != selected())
    {
        heldLow = heldHigh = 0;
        wantedMode = -1;
        if (menu == Menu::stepHeld)
            menu = Menu::none;
    }
    project.selected = (std::uint8_t) s;
    project.recordStep = track().first();
    settle();
}

void OxiOneSurface::pressSequencer (int s, bool shifted)
{
    if (isDown (keyMute) && ! shifted)
        device.setMuted (s, ! device.isMuted (s));
    else if (isDown (keyCopy))
    {
        copiedPattern = copyOf (s);
        copiedSteps.clear();
        letGo (keyCopy);
        say ("COPIED " + sequencerName (s));
    }
    else if (isDown (keyPaste))
    {
        letGo (keyPaste);
        select (s);
        if (copiedPattern == nullptr)
            return say ("NOTHING COPIED");
        if (! isSwappable (s))
            return;
        const std::uint8_t channel = pattern().tracks[0].channel;
        edit();
        auto fresh = std::make_unique<Pattern> (*copiedPattern);
        if (fresh->rows() == 1)
            fresh->tracks[0].channel = channel; // it goes on playing the same instrument
        project.playing.put ((size_t) s, std::move (fresh));
        settle();
        say ("PASTED IN " + sequencerName (s));
    }
    else
    {
        const bool again = s == selected() && menu == Menu::setup;
        select (s);
        if (shifted)
            menu = again ? Menu::none : Menu::setup;
    }
}

void OxiOneSurface::pressPage (int which, bool shifted)
{
    if (view == View::song || view == View::songPatterns)
    {
        if (! shifted)
            songPage = which;
        else if (which == 0 || which == 3)
            moveSlot (which == 0 ? -1 : 1);
        return;
    }
    if (shifted) // the arrows printed on them
    {
        constexpr int across[] = { -1, 0, 0, 1 }, up[] = { 0, 1, -1, 0 };
        return shift (across[which], up[which]);
    }
    const bool showsAll = view == View::steps && (hasStages() || isPlayer());
    if (isMatrix() || isPlayer() || ((showsAll || which * pageSteps >= pattern().mostSteps (line())) && ! isDown (keyCopy) && ! isDown (keyPaste)))
        return say (showsAll ? "ALL ON THE PADS" : "ONE PAGE ONLY");
    const int first = which * pageSteps;
    if (isDown (keyCopy))
    {
        copiedSteps.assign (pattern().steps[(size_t) line()].begin() + first, pattern().steps[(size_t) line()].begin() + first + pageSteps);
        letGo (keyCopy);
        return say ("PAGE COPIED");
    }
    if (isDown (keyPaste))
    {
        letGo (keyPaste);
        return pasteTo (first);
    }
    page = page == which && (which + 4) * pageSteps < pattern().mostSteps (line()) ? which + 4 : which; // pressed twice, the page four further on
    follows = false;
}

// ---- Changing what is there

// By one step or one note of the scale; within the start and the end, what goes out at one side comes in at the other.
void OxiOneSurface::shift (int across, int up)
{
    auto& p = edit();
    if (isMatrix())
    {
        auto& lane = laneNow();
        const bool isTrigger = laneOn() == Lane::trigger;
        const auto first = lane.steps.begin() + (isTrigger ? track().first() : lane.first()), last = first + (isTrigger ? track().length() : lane.length());
        if (across != 0)
            across > 0 ? std::rotate (first, last - 1, last) : std::rotate (first, first + 1, last);
        if (up != 0 && ! isTrigger)
            for (auto& s : lane.steps)
                nudgeCell (s.value, up, laneInfos[(size_t) laneOn()].low, laneInfos[(size_t) laneOn()].high);
        return;
    }
    auto& steps = p.steps[(size_t) line()];
    if (isPlayer())
        return;
    if (isDomino() && up != 0)
    {
        for (auto& s : p.steps[1])
            s.notes = Notes::each (s.notes, [&] (int n) { return std::clamp (scale().moved (n, up), 0, 127); });
        return;
    }
    if (up != 0 && p.rows() > 1)
        track().note = (std::uint8_t) std::clamp (track().note + up, 0, 127);
    if (up != 0)
        for (auto& s : steps)
            s.notes = Notes::each (s.notes, [&] (int n) { return std::clamp (p.rows() > 1 ? n + up : scale().moved (n, up), 0, 127); });
    if (across != 0)
    {
        const auto first = steps.begin() + track().first(), last = first + track().length();
        across > 0 ? std::rotate (first, last - 1, last) : std::rotate (first, first + 1, last);
    }
}

void OxiOneSurface::clearLine()
{
    if (view == View::song || view == View::songPatterns)
    {
        changeSong ([] (Song& song) { song = Song(); });
        return say ("SONG CLEARED");
    }
    auto& p = edit();
    if (view == View::mods)
    {
        for (auto& v : modNow().steps)
            v = 0;
        modNow().offset = 0;
        heldLow = heldHigh = 0;
        return say ("MOD " + std::to_string (modLane + 1) + " CLEARED");
    }
    if (isPlayer())
    {
        if (! isSwappable (selected()))
            return;
        auto fresh = copyOf (selected());
        fresh->clip = nullptr;
        project.playing.put ((size_t) selected(), std::move (fresh));
        return say ("FILE CLEARED");
    }
    p.steps[(size_t) line()].fill (Step());
    if (isMatrix())
        p.matrix[(size_t) line()] = Matrix();
    heldLow = heldHigh = 0;
    if (menu == Menu::stepHeld)
        menu = Menu::none;
    say (p.rows() > 1 ? "TRACK CLEARED" : isDomino() ? (line() == 0 ? "TRIGGERS CLEARED" : "NOTES CLEARED") : "SEQUENCE CLEARED");
}

void OxiOneSurface::duplicate()
{
    if (isMatrix() || isPlayer())
        return say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
    auto& p = edit();
    auto& steps = p.steps[(size_t) line()];
    const int first = track().first(), length = std::min (track().length(), p.mostSteps (line()) - first - track().length());
    if (length <= 0)
        return say ("NO ROOM");
    std::copy_n (steps.begin() + first, length, steps.begin() + first + track().length());
    track().end = (std::uint8_t) (track().end + length);
    say (std::to_string (track().length()) + " STEPS");
}

// The same music on twice as many steps, each half as long; or on half as many, where what falls between is lost.
void OxiOneSurface::stretch (bool longer)
{
    if (isMatrix() || hasStages() || isPlayer())
        return say (std::string ("NOT IN ") + modeNames[(int) pattern().getMode()]);
    const int first = track().first(), length = track().length(), division = divisionTimes (track().division, longer);
    if (division == track().division || (longer && length * 2 + first > maxSteps) || (! longer && length < 2))
        return say (longer ? "CANNOT EXPAND" : "CANNOT CONDENSE");
    auto& p = edit();
    auto& steps = p.steps[(size_t) line()];
    const auto was = steps;
    for (int i = 0; i < (longer ? length * 2 : length); ++i)
        steps[(size_t) (first + i)] = Step();
    for (int i = 0; i < length; ++i)
        if (longer)
            steps[(size_t) (first + i * 2)] = was[(size_t) (first + i)];
        else if (i % 2 == 0)
            steps[(size_t) (first + i / 2)] = was[(size_t) (first + i)];
    track().end = (std::uint8_t) (first + (longer ? length * 2 : (length + 1) / 2) - 1);
    track().division = (std::uint8_t) division;
    say (longer ? "EXPANDED" : "CONDENSED");
}

// A step, with those it is tied to.
void OxiOneSurface::copyFrom (int at)
{
    copiedSteps.clear();
    if (hasStages())
    {
        copiedSteps.push_back (step (at));
        return say ("COPIED");
    }
    const auto& steps = pattern().steps[(size_t) line()];
    do
        copiedSteps.push_back (steps[(size_t) at]);
    while (steps[(size_t) at].isOn() && steps[(size_t) at].getSound().gate >= gate::tie && ++at < maxSteps);
    say ("COPIED");
}

void OxiOneSurface::pasteTo (int at)
{
    if (copiedSteps.empty())
        return say ("NOTHING COPIED");
    auto& steps = edit().steps[(size_t) line()];
    for (size_t i = 0; i < copiedSteps.size() && at + (int) i < pattern().mostSteps (line()); ++i)
        steps[(size_t) at + i] = copiedSteps[i];
    say ("PASTED");
}

void OxiOneSurface::undo (bool again)
{
    auto& from = again ? future : past;
    if (from.empty())
        return say (again ? "NOTHING TO REDO" : "NOTHING TO UNDO");
    auto entry = std::move (from.back());
    from.pop_back();
    if (entry.song != nullptr)
    {
        (again ? past : future).push_back ({ 0, nullptr, std::make_unique<Song> (project.song()) });
        project.song() = *entry.song;
        project.refreshSong();
        say (again ? "SONG: REDO" : "SONG: UNDO");
        return edited();
    }
    (again ? past : future).push_back ({ entry.sequencer, std::make_unique<Pattern> (project.playing.edited ((size_t) entry.sequencer)), nullptr, project.slot[(size_t) entry.sequencer] });
    project.slot[(size_t) entry.sequencer] = entry.slot;
    project.playing.put ((size_t) entry.sequencer, std::move (entry.was));
    select (entry.sequencer);
    say (again ? "REDO" : "UNDO");
    edited();
}

void OxiOneSurface::setMode (Mode m)
{
    if (! isSwappable (selected()))
        return;
    edit();
    auto fresh = copyOf (selected());
    const auto was = fresh->getMode();
    if (was == m)
        return;
    if (was == Mode::domino)
        convert::fromDomino (*fresh);
    else if (was == Mode::saga)
        convert::fromSaga (*fresh);
    fresh->mode = (std::uint8_t) m;
    if (m == Mode::domino || m == Mode::saga) // of a drum line or a tune by luck, too, what there is
    {
        if (was == Mode::multitrack || was == Mode::matriceal)
            for (size_t r = 1; r < numRows; ++r)
                fresh->steps[r].fill (Step());
        for (auto& s : fresh->steps[0])
            if (was == Mode::stochastic && s.getSound().muted)
                s = Step();
        m == Mode::domino ? convert::toDomino (*fresh) : convert::toSaga (*fresh);
    }
    if (fresh->rows() > 1 && (was < Mode::multitrack || was == Mode::stochastic))
        for (size_t r = 1; r < numRows; ++r)
            fresh->tracks[r].channel = fresh->tracks[0].channel.get();
    if (was == Mode::stochastic && m != was) // its rests are steps no longer
        for (auto& s : fresh->steps[0])
            if (s.getSound().muted)
                s = Step();
    if (m == Mode::matriceal)
        for (auto& t : fresh->tracks)
        {
            t.init = (std::uint8_t) std::min<int> (t.init, laneSteps - 1);
            t.end = (std::uint8_t) std::min<int> (t.end, laneSteps - 1);
        }
    if (view != View::keys)
        view = View::steps;
    page = 0;
    for (auto& row : fresh->steps)
        for (auto& s : row)
            if (const auto notes = s.notes.get(); Notes::count (notes) > fresh->mostNotes())
            {
                std::uint64_t kept = 0;
                for (int i = 0; i < fresh->mostNotes(); ++i)
                    kept = Notes::with (kept, Notes::at (notes, i), 8);
                s.notes = kept;
            }
    const bool needsFile = m == Mode::player && fresh->clip == nullptr;
    project.playing.put ((size_t) selected(), std::move (fresh));
    project.selectedRow = 0;
    heldLow = heldHigh = 0;
    say (needsFile ? "SHIFT+PERF: FILE" : std::string ("MODE ") + modeNames[(int) m]);
}

void OxiOneSurface::tapTempo (double seconds)
{
    if (! taps.empty() && seconds - taps.back() > 2.5)
        taps.clear();
    taps.push_back (seconds);
    if (taps.size() > 5)
        taps.erase (taps.begin());
    if (taps.size() >= 2 && taps.back() > taps.front())
        device.setTempo (std::clamp (60.0 * (double) (taps.size() - 1) / (taps.back() - taps.front()), 20.0, 300.0));
}

// ---- Knobs

std::vector<OxiOneSurface::Knob> OxiOneSurface::knobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    const auto& s = step (firstHeld());
    const auto sound = s.getSound();
    const auto climb = s.getClimb();
    const auto onSound = [self] (auto change) { return [self, change] (int by) { self->changeSteps ([&] (Step& x) { x.changeSound ([&] (Sound& w) { change (w, by); }); }); }; };
    const auto onClimb = [self] (auto change) { return [self, change] (int by) { self->changeSteps ([&] (Step& x) { x.changeClimb ([&] (Climb& w) { change (w, by); }); }); }; };
    const auto limited = [] (int v, int by, int low, int high) { return std::clamp (v + by, low, high); };
    const auto direction = [self, limited] { return [self, limited] (int by) { self->edit(); auto& t = self->track(); t.direction = (std::uint8_t) limited (t.direction, by, 0, (int) Direction::count - 1); }; };
    const auto division = [self, limited] { return [self, limited] (int by) { self->edit(); auto& t = self->lead(); t.division = (std::uint8_t) limited (t.division, by, 0, numDivisions - 1); }; };
    const auto channel = [self, limited] { return [self, limited] (int by) { self->edit(); auto& t = self->lead(); t.channel = (std::uint8_t) limited (t.channel, by, 0, 15); }; };
    const auto channelText = std::to_string (lead().channel + 1);
    const std::string directionText = directionNames[std::min<int> (track().direction, (int) Direction::count - 1)], divisionText = divisions[std::min<int> (lead().division, numDivisions - 1)].name;

    switch (menu)
    {
        case Menu::setup:
        {
            const int mode = wantedMode >= 0 ? wantedMode : (int) pattern().getMode();
            std::vector<Knob> all {
                { "Ch", channelText, channel(), {} },
                { "Voice", std::to_string (std::min<int> (pattern().voices, hasStages() ? 4 : 7)), [self, limited] (int by) { auto& p = self->edit(); const int most = self->hasStages() ? 4 : 7; p.voices = (std::uint8_t) limited (std::min<int> (p.voices, most), by, 1, most); }, {} },
                { "In", launchAt::names[std::min<int> (project.launch, launchAt::count - 1)], [self] (int by) { nudgeCell (self->project.launch, by, 0, launchAt::count - 1); self->edited(); }, {} },
                { wantedMode >= 0 ? "*Mode" : "Mode", modeNames[mode],
                  [self, mode] (int by) { self->wantedMode = std::clamp (mode + by, 0, (int) Mode::count - 1); },
                  [self, mode] { self->wantedMode = -1; self->setMode ((Mode) mode); } },
            };
            if (isChords())
                all.push_back ({ "BasCh", pattern().bassChannel == 0 ? "Same" : std::to_string (pattern().bassChannel), [self, limited] (int by) { auto& p = self->edit(); p.bassChannel = (std::uint8_t) limited (p.bassChannel, by, 0, 16); }, {} });
            return all;
        }
        case Menu::track:
            if (isMatrix())
            {
                auto& m = pattern().matrix[(size_t) line()];
                constexpr const char* types[] = { "All", "First", "Tied" };
                const auto cell = [self] (auto& c, int low, int high) { return [self, &c, low, high] (int by) { self->edit(); nudgeCell (c, by, low, high); }; };
                return {
                    { "Ch", channelText, channel(), {} },
                    { "Ofs", noteName (track().note), cell (track().note, 0, 127), {} },
                    { "RLen", m.restart == 0 ? "Off" : std::to_string (m.restart), cell (m.restart, 0, 128), {} },
                    { "Puls", types[std::min<int> (m.pulseType, Matrix::numPulseTypes - 1)], cell (m.pulseType, 0, Matrix::numPulseTypes - 1), {} },
                    { "Div", divisionText, division(), {} },
                    { "Dir", directionText, direction(), {} },
                    { "IntMn", signedText (m.low), cell (m.low, -24, 0), {} },
                    { "IntMx", signedText (m.high), cell (m.high, 0, 24), {} },
                };
            }
            if (pattern().rows() > 1)
                return {
                    { "Ch", channelText, channel(), {} },
                    { "Ofs", noteName (track().note), [self] (int by) { self->edit(); self->shift (0, by); }, {} },
                    { "Div", divisionText, division(), {} },
                    { "Dir", directionText, direction(), {} },
                    { "T.Swg", track().swing == 0 ? "Same" : percent (track().swing), [self] (int by)
                      {
                          self->edit();
                          auto& w = self->track().swing;
                          const int v = (w == 0 ? 9 : (int) w) + by;
                          w = (std::uint8_t) (v < 10 ? 0 : std::min (v, 90));
                      }, {} },
                };
            return {
                { "Oct", signedText (octave), [self, limited] (int by) { self->octave = limited (self->octave, by, -4, 6); }, [self] { self->octave = 0; } },
                { "Dir", directionText, direction(), {} },
                { "Trns", signedText (device.transposeOf (selected())), [self, limited] (int by) { self->device.setTranspose (self->selected(), limited (self->device.transposeOf (self->selected()), by, -24, 24)); },
                  [self] { self->device.setTranspose (self->selected(), 0); } },
                { "Div", divisionText, division(), {} },
            };
        case Menu::stepHeld:
        case Menu::stepsAll:
        {
            if (isMatrix())
                return matrixKnobs();
            const int which = menuPage % pagesOf (menu) + (isDomino() && menuPage % pagesOf (menu) == 1 ? 1 : 0); // a DOMINO's notes have no page of repeats
            if (hasStages() && which < 2)
                return stageKnobs();
            if (which == 0)
                return {
                    { "Vel", std::to_string (sound.velocity), onSound ([limited] (Sound& w, int by) { w.velocity = limited (w.velocity, by, 1, 127); }), {} },
                    { "Note", s.isOn() ? noteName (Notes::at (s.notes, 0)) : "-", [self] (int by)
                      {
                          const bool many = self->pattern().rows() > 1;
                          self->changeSteps ([&] (Step& x) { x.notes = Notes::each (x.notes, [&] (int n) { return std::clamp (many ? n + by : self->scale().moved (n, by), 0, 127); }); });
                      }, {} },
                    { "Gate", gateText (sound.gate), onSound ([limited] (Sound& w, int by) { w.gate = limited (w.gate, by, gate::shortest, gate::legato); }), {} },
                    { "Trig", whenText (sound.trig), onSound ([limited] (Sound& w, int by) { w.trig = limited (w.trig, by, 0, when::numConditions - 1); }), {} },
                };
            if (which == 1)
                return {
                    { "Rept", std::to_string (sound.repeats), onSound ([limited] (Sound& w, int by) { w.repeats = limited (w.repeats, by, 1, 15); }), {} },
                    { "Durat", "x" + std::to_string (sound.duration), onSound ([limited] (Sound& w, int by) { w.duration = limited (w.duration, by, 1, 15); }), {} },
                    { "Rpt%", whenText (sound.repeatChance), onSound ([limited] (Sound& w, int by) { w.repeatChance = limited (w.repeatChance, by, 0, when::numConditions - 1); }), {} },
                    { "CVGld", percent (sound.glide), onSound ([limited] (Sound& w, int by) { w.glide = limited (w.glide, by, 0, 100); }), {} },
                    { "Ramp", signedText (climb.ramp) + "%", onClimb ([limited] (Climb& w, int by) { w.ramp = limited (w.ramp, by, -70, 70); }), {} },
                    { "Offst", signedText (sound.offset) + "%", onSound ([limited] (Sound& w, int by) { w.offset = limited (w.offset, by, -45, 45); }), {} },
                    { "Rng", std::to_string (sound.range), onSound ([limited] (Sound& w, int by) { w.range = limited (w.range, by, 0, 24); }), {} },
                };
            if (which == 3)
            {
                const auto c = s.getChord();
                const auto onChord = [self] (auto change) { return [self, change] (int by) { self->changeSteps ([&] (Step& x) { x.changeChord ([&] (Chord& w) { change (w, by); }); }); }; };
                return {
                    { "Type", chordTypes[(size_t) c.type].name, onChord ([limited] (Chord& w, int by) { w.type = limited (w.type, by, 0, numChordTypes - 1); }), {} },
                    { "Voic", voicingNames[c.voicing], onChord ([limited] (Chord& w, int by) { w.voicing = limited (w.voicing, by, 0, Chord::numVoicings - 1); }), {} },
                    { "Sprd", std::to_string (c.spread), onChord ([limited] (Chord& w, int by) { w.spread = limited (w.spread, by, 0, Chord::mostSpread); }), {} },
                    { "Strm", signedText (c.strum), onChord ([limited] (Chord& w, int by) { w.strum = limited (w.strum, by, -100, 100); }), {} },
                    { "Bass", pattern().bass ? "On" : "Off", [self] (int by) { self->edit().bass = by > 0 ? 1 : 0; }, {} },
                };
            }
            constexpr const char* modes[] = { "Wrap", "Clip", "Pend", "Hold" };
            constexpr const char* whats[] = { "Step", "Rept", "All" };
            return {
                { "Amt", signedText (climb.amount), onClimb ([limited] (Climb& w, int by) { w.amount = limited (w.amount, by, -24, 24); }), {} },
                { "Acml+", signedText (climb.up), onClimb ([limited] (Climb& w, int by) { w.up = limited (w.up, by, 0, 24); }), {} },
                { "Mode", modes[climb.mode], onClimb ([limited] (Climb& w, int by) { w.mode = limited (w.mode, by, 0, Climb::numModes - 1); }), {} },
                { "Trig", whats[climb.what], onClimb ([limited] (Climb& w, int by) { w.what = limited (w.what, by, 0, Climb::numWhats - 1); }), {} },
                { "Acm%", whenText (climb.chance), onClimb ([limited] (Climb& w, int by) { w.chance = limited (w.chance, by, 0, when::numConditions - 1); }), {} },
                { "Acml-", "-" + std::to_string (climb.down), onClimb ([limited] (Climb& w, int by) { w.down = limited (w.down, -by, 0, 24); }), {} },
                { "%Mde", climb.skips ? "Skip" : "Ignor", onClimb ([] (Climb& w, int by) { w.skips = by > 0; }), {} },
            };
        }
        case Menu::file:
            return { { "MIDI", pattern().clip == nullptr ? "Load" : "Other", {}, [self] { self->menu = Menu::none; self->device.chooseMidiFile (self->selected()); } } };
        case Menu::groove:
        {
            const auto cell = [self] (auto& c, int low, int high) { return [self, &c, low, high] (int by) { nudgeCell (c, by, low, high); self->edited(); }; };
            const int g = std::min<int> (project.groove, (int) grooves.size());
            return {
                { "Accnt", signedText (project.grooveAccent), cell (self->project.grooveAccent, -100, 100), {} },
                { "Time", signedText (project.grooveTime), cell (self->project.grooveTime, -100, 100), {} },
                { "Grov", g == 0 ? "Off" : grooves[(size_t) (g - 1)].name, cell (self->project.groove, 0, (int) grooves.size()), {} },
                { "Len", std::to_string (project.grooveLength), cell (self->project.grooveLength, 1, 16), {} },
            };
        }
        case Menu::nudge:
        {
            std::vector<Knob> all;
            for (int i = 0; i < numSequencers; ++i)
                all.push_back ({ sequencerName (i), signedText (project.nudge[(size_t) i]), [self, i] (int by) { nudgeCell (self->project.nudge[(size_t) i], by, -100, 100); self->edited(); }, {} });
            return all;
        }
        case Menu::config:
        {
            constexpr const char* sources[] = { "Int", "Song", "MIDI", "Clock" };
            const auto rate = [self] (Cell<std::uint8_t>& c) { return [self, &c] (int by) { nudgeCell (c, by, 0, (int) clockRates.size() - 1); self->edited(); }; };
            return {
                { "Sync", sources[std::clamp (device.syncSource(), 0, 3)], [self, limited] (int by) { self->device.setSyncSource (limited (self->device.syncSource(), by, 0, 3)); }, {} },
                { "ClkIn", clockRates[std::min<size_t> (project.clockIn, clockRates.size() - 1)].name, rate (self->project.clockIn), {} },
                { "ClkOut", clockRates[std::min<size_t> (project.clockOut, clockRates.size() - 1)].name, rate (self->project.clockOut), {} },
            };
        }
        case Menu::recording:
            return {
                { "RecQt", project.recordsLoose ? "Off" : "On", [self] (int by) { self->project.recordsLoose = by > 0 ? 0 : 1; }, {} },
                { "Step", project.stepRecording ? "On" : "Off", [self] (int by) { self->project.stepRecording = by > 0 ? 1 : 0; self->project.recording = 0; }, {} },
                { "Pos", std::to_string (project.recordStep + 1), [self, limited] (int by) { self->project.recordStep = limited (self->project.recordStep, by, 0, maxSteps - 1); }, {} },
            };
        case Menu::socket:
        {
            const auto voice = [self] (Cell<std::uint8_t>& c) { return [self, &c] (int by) { nudgeCell (c, by, 0, 7); self->edited(); }; };
            if (socket < numCvs)
            {
                auto& c = self->project.cvs[(size_t) socket];
                const int source = c.type - CvSocket::firstSource;
                std::vector<Knob> all { { "Type", c.type == CvSocket::pitch ? "Pitch" : c.type == CvSocket::velocity ? "Vel" : textOfSource (source), [self, &c] (int by) { nudgeCell (c.type, by, 0, CvSocket::numTypes - 1); self->edited(); }, {} },
                };
                if (source < 0)
                    all.push_back ({ "Voice", std::to_string (std::min<int> (c.voice, 7) + 1), voice (c.voice), {} });
                if (c.type != CvSocket::velocity)
                    all.push_back ({ "Offst", signedText (c.offset), [self, &c] (int by) { nudgeCell (c.offset, by, -48, 48); self->edited(); }, {} });
                return all;
            }
            auto& c = self->project.gates[(size_t) (socket - numCvs)];
            constexpr const char* types[] = { "Trig", "Clock", "Accnt", "Over" };
            std::vector<Knob> all { { "Type", types[std::min<int> (c.type, GateSocket::numTypes - 1)], [self, &c] (int by) { nudgeCell (c.type, by, 0, GateSocket::numTypes - 1); self->edited(); }, {} } };
            if (c.type == GateSocket::clock)
                all.push_back ({ "Rate", divisions[std::min<int> (c.division, numDivisions - 1)].name, [self, &c] (int by) { nudgeCell (c.division, by, 0, numDivisions - 1); self->edited(); }, {} });
            else if (c.type == GateSocket::over)
                all.push_back ({ "Src", textOfSource (std::min<int> (c.voice, numModSources - 1)), [self, &c] (int by) { nudgeCell (c.voice, by, 0, numModSources - 1); self->edited(); }, {} });
            else
                all.push_back ({ "Voice", std::to_string (std::min<int> (c.voice, 7) + 1), voice (c.voice), {} });
            if (c.type == GateSocket::accent || c.type == GateSocket::over)
                all.push_back ({ "Thrsh", std::to_string (c.threshold), [self, &c] (int by) { nudgeCell (c.threshold, by, 0, 127); self->edited(); }, {} });
            all.push_back ({ "Mode", c.falls ? "S-Trg" : "V-Trg", [self, &c] (int by) { c.falls = by > 0 ? 1 : 0; self->edited(); }, {} });
            return all;
        }
        case Menu::euclid:
        case Menu::randomise:
        case Menu::wander: return generatorKnobs();
        case Menu::arp:
        {
            const bool ofSteps = arpIsOfSteps();
            auto& a = ofSteps ? pattern().gridArp : pattern().keyArp;
            const auto cell = [self] (auto& c, int low, int high) { return [self, &c, low, high] (int by) { self->edit(); nudgeCell (c, by, low, high); }; };
            if (menuPage % 2 == 1)
            {
                std::vector<Knob> all { { "Rot", signedText (a.turned), cell (a.turned, -31, 31), {} } };
                if (! ofSteps)
                    all.push_back ({ "Latch", project.latch ? "On" : "Off", [self] (int by) { self->project.latch = by > 0 ? 1 : 0; }, {} });
                return all;
            }
            return {
                { "Type", Arpeggio::names[std::min<int> (a.type, Arpeggio::numTypes - 1)], cell (a.type, 0, Arpeggio::numTypes - 1), {} },
                { "OctV", signedText (a.octaves), cell (a.octaves, -7, 7), {} },
                { "Gate", percent (a.gate), cell (a.gate, gate::shortest, gate::longest), {} },
                { "Div", divisions[std::min<int> (a.division, numDivisions - 1)].name, cell (a.division, 0, numDivisions - 1), {} },
                { "Accnt", signedText (a.accent), cell (a.accent, -100, 100), {} },
                { "Leng", std::to_string (a.length), cell (a.length, 1, 32), {} },
                { "Puls", std::to_string (a.pulses), cell (a.pulses, 1, 32), {} },
                { "Rept", std::to_string (a.repeats), cell (a.repeats, 0, 16), {} },
            };
        }
        case Menu::modLane:
        case Menu::lfo:
        case Menu::inputs:
        {
            const auto cell = [self] (auto& c, int low, int high) { return [self, &c, low, high] (int by) { self->edit(); nudgeCell (c, by, low, high); }; };
            const auto place = [&cell] (std::string name, Cell<std::uint8_t>& c) { return Knob { std::move (name), modInfos[std::min<size_t> (c, modInfos.size() - 1)].name, cell (c, 0, (int) ModTo::count - 1), {} }; };
            const auto sends = [&cell] (std::string name, Cell<std::uint8_t>& c) { return Knob { std::move (name), textOfSend (c), cell (c, 0, send::count - 1), {} }; };
            if (menu == Menu::inputs)
            {
                std::vector<Knob> all;
                for (int i = 0; i < 2; ++i)
                {
                    auto& in = self->project.inputs[(size_t) i];
                    const auto n = std::to_string (i + 1);
                    all.push_back ({ "In" + n, in.sequencer == 0 ? "Shown" : sequencerName (in.sequencer - 1), cell (in.sequencer, 0, numSequencers), {} });
                    all.push_back (place ("Dst" + n, in.to));
                    all.push_back ({ "Amt" + n, signedText (in.amount), cell (in.amount, -100, 100), {} });
                    all.push_back (sends ("CC" + n, in.sends));
                }
                return all;
            }
            if (menu == Menu::lfo)
            {
                auto& l = pattern().lfos[(size_t) (menuPage % numLfos)];
                return {
                    { "Wave", waves::names[std::min<int> (l.wave, waves::count - 1)], cell (l.wave, 0, waves::count - 1), {} },
                    { "Rate", textOfRate (l.rate), cell (l.rate, -numDivisions, 100), {} },
                    { "Amt", signedText (l.amount), cell (l.amount, -100, 100), {} },
                    place ("InDst", l.to),
                    { "Retrg", l.retrigger ? "On" : "Off", cell (l.retrigger, 0, 1), {} },
                    { "Phase", percent (l.phase), cell (l.phase, 0, 99), {} },
                    { "Offst", signedText (l.offset), cell (l.offset, -100, 100), {} },
                    sends ("Dst", l.sends),
                };
            }
            auto& l = modNow();
            if (menuPage % 2 == 0)
                return {
                    place ("Dst1", l.to[0]),
                    { "Amt1", signedText (l.amount[0]), cell (l.amount[0], -100, 100), {} },
                    sends ("CC 1", l.sends[0]),
                    { "Max", std::to_string (l.high), cell (l.high, -127, 127), {} },
                    place ("Dst2", l.to[1]),
                    { "Amt2", signedText (l.amount[1]), cell (l.amount[1], -100, 100), {} },
                    sends ("CC 2", l.sends[1]),
                    { "Min", std::to_string (l.low), cell (l.low, -127, 127), {} },
                };
            return {
                { "Div", divisions[std::min<int> (l.division, numDivisions - 1)].name, cell (l.division, 0, numDivisions - 1), {} },
                { "Smoth", percent (l.smooth), cell (l.smooth, 0, 100), {} },
                { "Link", l.linked ? "Yes" : "No", cell (l.linked, 0, 1), {} },
                { "Rand", percent (l.random), cell (l.random, 0, 100), {} },
                { "Mute", l.muted ? "On" : "Off", cell (l.muted, 0, 1), {} },
                { "Init", std::to_string (l.init + 1), cell (l.init, 0, maxSteps - 1), {} },
                { "End", std::to_string (l.end + 1), cell (l.end, 0, maxSteps - 1), {} },
            };
        }
        case Menu::none: break;
    }

    // No page open: the four of the home page.
    if (view == View::mods)
        return modKnobs();
    if (view == View::song || view == View::songPatterns)
        return songKnobs();
    if (view == View::loop)
        return loopKnobs();
    if (view == View::perform)
        return transposeKnobs();
    if (view == View::keys)
        return { { "VEL", std::to_string (keyVelocity), [self, limited] (int by) { self->keyVelocity = limited (self->keyVelocity, by, 1, 127); }, {} },
                 { "BASE", noteName (keyOctave * 12), [self, limited] (int by) { self->keyOctave = limited (self->keyOctave, by, 0, 3); }, {} } };
    if (isDown (keyShift))
        return { { "BPM", {}, [self] (int by) { self->device.setTempo (std::clamp (self->device.tempo() + by, 20.0, 300.0)); }, {} },
                 { "SWNG", {}, [self, limited] (int by) { auto& p = self->edit(); p.swing = (std::uint8_t) limited (p.swing, by, 10, 90); }, [self] { self->edit().swing = 50; } },
                 { "SCAL", {}, [self, limited] (int by)
                   {
                       auto& p = self->edit();
                       if (by < 0 && p.scale == 0 && p.leader == 0) // below them all: another sequencer's chords
                           p.leader = (std::uint8_t) (self->selected() == 0 ? 2 : 1);
                       else if (p.leader != 0)
                           p.leader = by > 0 ? 0 : p.leader.get();
                       else
                           p.scale = (std::uint8_t) limited (p.scale, by, 0, numScales - 1);
                   }, [self] { auto& p = self->edit(); p.scale = 0; p.leader = 0; } },
                 { "ROOT", {}, [self, limited] (int by)
                   {
                       auto& p = self->edit();
                       if (p.leader != 0) // which one it follows; never itself
                       {
                           const int wanted = limited (p.leader, by, 1, numSequencers);
                           if (wanted != self->selected() + 1)
                               p.leader = (std::uint8_t) wanted;
                           else if (const int past = wanted + (by > 0 ? 1 : -1); past >= 1 && past <= numSequencers)
                               p.leader = (std::uint8_t) past;
                       }
                       else
                           p.root = (std::uint8_t) limited (p.root, by, 0, 119);
                   }, [self] { self->edit().root = 48; } } };
    if (isMatrix())
        return matrixKnobs();
    return { { "VEL",  {}, onSound ([limited] (Sound& w, int by) { w.velocity = limited (w.velocity, by, 1, 127); }), [self] { self->turnTo (View::velocity); } },
             { "OCT",  {}, [self, limited] (int by) { if (self->pattern().rows() > 1) self->shift (0, by * 12); else if (self->isTune()) { auto& root = self->edit().root; root = (std::uint8_t) (std::clamp (root / 12 + by, 0, 8) * 12 + root % 12); } else self->octave = limited (self->octave, by, -4, 6); }, [self] { self->octave = 0; } },
             { "GATE", {}, onSound ([limited] (Sound& w, int by) { w.gate = limited (w.gate, by, gate::shortest, gate::legato); }), [self] { self->turnTo (View::gates); } },
             { "REPT", {}, onSound ([limited] (Sound& w, int by) { w.repeats = limited (w.repeats, by, 1, 15); }), [self] { self->turnTo (View::repeats); } } };
}

// What a stage held has, or all of them: a trigger's rhythm, a note's sound, or both.
std::vector<OxiOneSurface::Knob> OxiOneSurface::stageKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    const auto& s = step (firstHeld());
    const auto w = s.getSound();
    const auto on = [self] (int Sound::* what, int low, int high)
    {
        return [self, what, low, high] (int by) { self->changeSteps ([&] (Step& x) { x.changeSound ([&] (Sound& sound) { sound.*what = std::clamp (sound.*what + by, low, high); }); }); };
    };
    const Knob velocity { "Vel", std::to_string (w.velocity), on (&Sound::velocity, 1, 127), {} }, gate { "Gate", gateText (w.gate), on (&Sound::gate, gate::shortest, gate::legato), {} };
    const Knob note { "Note", Notes::count (s.notes) > 1 ? std::to_string (Notes::count (s.notes)) + " nts" : s.isOn() ? noteName (Notes::at (s.notes, 0)) : "-",
                      [self] (int by) { self->changeSteps ([&] (Step& x) { x.notes = Notes::each (x.notes, [&] (int n) { return std::clamp (self->scale().moved (n, by), 0, 127); }); }); }, {} };
    const Knob chance { "Trig", whenText (w.trig), on (&Sound::trig, 0, when::numConditions - 1), {} }, range { "Rng", std::to_string (w.range), on (&Sound::range, 0, 24), {} };
    const Knob glide { "CVGld", percent (w.glide), on (&Sound::glide, 0, 100), {} }, offset { "Offst", signedText (w.offset) + "%", on (&Sound::offset, -45, 45), {} };
    const Knob lasts { isSaga() ? "Dur" : "Durat", isSaga() ? std::to_string (w.duration) : "x" + std::to_string (w.duration), on (&Sound::duration, 1, 15), {} };
    const Knob repeats { "Rept", std::to_string (w.repeats), on (&Sound::repeats, 1, 15), {} }, again { "Rpt%", whenText (w.repeatChance), on (&Sound::repeatChance, 0, when::numConditions - 1), {} };
    const Knob ramp { "Ramp", signedText (s.getClimb().ramp) + "%", [self] (int by) { self->changeSteps ([&] (Step& x) { x.changeClimb ([&] (Climb& c) { c.ramp = std::clamp (c.ramp + by, -70, 70); }); }); }, {} };
    if (isDomino())
        return line() == 0 ? std::vector<Knob> { repeats, again, lasts, chance, ramp, offset } : std::vector<Knob> { velocity, note, gate, chance, range, glide };
    if (menuPage % pagesOf (menu) == 1)
        return { repeats, again, ramp };
    return { velocity, note, gate, lasts, offset, glide, range, chance };
}

std::vector<OxiOneSurface::Knob> OxiOneSurface::generatorKnobs() const
{
    auto* self = const_cast<OxiOneSurface*> (this);
    if (menu == Menu::wander)
    {
        const auto& w = pattern().wander;
        constexpr const char* names[] = { "Vel", "Oct", "Gate", "Rept", "Trig%", "Note", "Retri" };
        std::vector<Knob> all;
        for (int i = 0; i < 7; ++i)
            all.push_back ({ names[i], i == 6 ? signedText (*w.all()[6]) : percent (*w.all()[(size_t) i]),
                             [self, i] (int by) { nudgeCell (*self->edit().wander.all()[(size_t) i], by, i == 6 ? -100 : 0, 100); }, {} });
        return all;
    }
    // With SHIFT a knob is set without writing anything yet.
    const auto set = [self] (int& v, int low, int high) { return [self, &v, low, high] (int by) { v = std::clamp (v + by, low, high); if (! self->isDown (keyShift)) self->generate(); }; };
    if (menu == Menu::randomise)
    {
        auto& r = self->randomising;
        if (isMatrix())
            return { { "Rnd", percent (r.amount), set (r.amount, 0, 100), [self] { ++self->seed; self->generate(); } } };
        constexpr const char* special[] = { "Flip", "Pitch", "Order", "Human" };
        return { { "Bias", signedText (r.bias), set (r.bias, -24, 24), {} }, { "Rang", std::to_string (r.range), set (r.range, 0, 24), {} }, { "Rand", percent (r.amount), set (r.amount, 0, 100), {} },
                 { "Den", r.density >= 1 ? percent (r.density) : special[r.density - RandomSettings::least], set (r.density, RandomSettings::least, RandomSettings::most),
                   [self] { ++self->seed; self->generate(); } } };
    }
    auto& e = self->euclidean;
    const auto yes = [] (int v) { return percent (v); };
    if (isMatrix())
        return { { "eLen", std::to_string (std::min (e.length, laneSteps)), set (e.length, 1, laneSteps), {} }, { "ePuls", std::to_string (e.pulses), set (e.pulses, 0, laneSteps), {} },
                 { "eRot", signedText (e.turned), set (e.turned, -16, 16), {} } };
    if (menuPage % pagesOf (menu) == 2) // drums made up while it plays, over what is there
    {
        auto& d = pattern().drums;
        auto& mine = d.density[(size_t) line()];
        const auto cell = [self] (Cell<std::uint8_t>& c, int high) { return [self, &c, high] (int by) { self->edit(); nudgeCell (c, by, 0, high); }; };
        return { { "Drum%", mine == 0 ? "Off" : percent (mine), cell (mine, 100), {} }, { "X", std::to_string (d.x), cell (d.x, 127), {} }, { "Y", std::to_string (d.y), cell (d.y, 127), {} },
                 { "Chaos", percent (d.chaos), cell (d.chaos, 100), {} } };
    }
    if (menuPage % pagesOf (menu) == 0)
        return { { "eLen", std::to_string (e.length), set (e.length, 1, maxSteps), {} }, { "ePuls", std::to_string (e.pulses), set (e.pulses, 0, maxSteps), {} },
                 { "eRot", signedText (e.turned), set (e.turned, -64, 64), {} }, { "Dens", signedText (e.density), set (e.density, -100, 100), {} },
                 { "NteR", std::to_string (e.noteRange), set (e.noteRange, 0, 24), {} }, { "Nte%", yes (e.noteChance), set (e.noteChance, 0, 100), {} },
                 { "OctR", signedText (e.octaves), set (e.octaves, -3, 3), {} },
                 { "eInv", e.inverted ? "On" : "Off", [self] (int by) { self->euclidean.inverted = by > 0; if (! self->isDown (keyShift)) self->generate(); }, {} } };
    constexpr const char* orders[] = { "Line", "Rand", "Ping", "Shufl" };
    constexpr const char* locks[] = { "Off", "Pitch", "Rhyth", "Both" };
    constexpr const char* logics[] = { "AND", "XOR", "Accnt" };
    return { { "Tie%", yes (e.tie), set (e.tie, 0, 100), {} }, { "eLen2", std::to_string (e.length2), set (e.length2, 1, maxSteps), {} },
             { "eRot2", signedText (e.turned2), set (e.turned2, -64, 64), {} }, { "NtOrd", orders[e.order], set (e.order, 0, EuclidSettings::numOrders - 1), {} },
             { "Lock", locks[e.lock], set (e.lock, 0, EuclidSettings::numLocks - 1), {} }, { "Puls2", std::to_string (e.pulses2), set (e.pulses2, 0, maxSteps), {} },
             { "Logic", logics[e.logic], set (e.logic, 0, EuclidSettings::numLogics - 1), {} }, { "Vel%", yes (e.velocity), set (e.velocity, 0, 100), {} } };
}

void OxiOneSurface::generate()
{
    auto& p = edit();
    if (const int now = selected() * numRows + line(); std::exchange (generateFor, now) != now || generateFrom == nullptr)
        generateFrom = copyOf (selected());
    if (isMatrix())
        return generateLane();
    const int base = p.rows() > 1 ? (int) track().note : (int) p.root;
    if (menu == Menu::randomise)
        generate::withRandom (p, *generateFrom, line(), randomising, base, seed);
    else
        generate::withEuclid (p, *generateFrom, line(), euclidean, base, seed);
}

void OxiOneSurface::turn (int knob, int by)
{
    const std::lock_guard guard (project.lock);
    if (lastKnob != knob)
        gestureSaved = false; // turned on and on, a knob is one change
    lastKnob = knob;
    chooseLayer (knob);
    const auto all = knobs();
    const size_t which = (size_t) (knob + (lowerRow[(size_t) knob] && (size_t) knob + 4 < all.size() ? 4 : 0));
    if (which < all.size() && all[which].turn && by != 0)
        all[which].turn (by);
    if (menu == Menu::none && hasHomeKnobs() && isDown (keyShift))
    {
        const auto& p = pattern();
        const std::string now[] = { std::to_string ((int) std::lround (device.tempo())) + (device.followsSong() ? " (SONG)" : ""), percent (p.swing), p.leader != 0 ? "HARMON" : scales[p.scale].name, p.leader != 0 ? sequencerName (p.leader - 1) : noteName (p.root) };
        say (std::string (all[(size_t) knob].name) + " " + now[knob]);
    }
    else if (isMatrix() && menu == Menu::none && hasHomeKnobs())
    {
        const auto now = knobs();
        if ((size_t) knob < now.size())
            say (now[(size_t) knob].name + " " + now[(size_t) knob].value);
    }
    else if (menu == Menu::none && hasHomeKnobs() && knob != 1)
    {
        // Every step moved by as much; say where the first of them is.
        for (int i = track().first(); i < track().first() + track().length(); ++i)
            if (step (i).isOn())
            {
                const auto s = step (i).getSound();
                say (std::string (all[(size_t) knob].name) + " " + (knob == 0 ? std::to_string (s.velocity) : knob == 2 ? gateText (s.gate) : std::to_string (s.repeats)));
                break;
            }
    }
}

void OxiOneSurface::tap (int knob)
{
    const std::lock_guard guard (project.lock);
    gestureSaved = false;
    lastKnob = -1;
    chooseLayer (knob);
    const auto all = knobs();
    if (all.size() > 4)
    {
        // Of the lanes, the first push chooses the one the knob is at.
        if (const int at = knob + (lowerRow[(size_t) knob] ? 4 : 0); view == View::mods && menu == Menu::none && modLane != at)
            modLane = at;
        else
        {
            lowerRow[(size_t) knob] = ! lowerRow[(size_t) knob];
            if (view == View::mods && menu == Menu::none)
                modLane = knob + (lowerRow[(size_t) knob] ? 4 : 0);
        }
    }
    else if ((size_t) knob < all.size() && all[(size_t) knob].tap)
        all[(size_t) knob].tap();
    settle();
}

// ---- What is to be seen

std::string OxiOneSurface::titleOf (Menu m) const
{
    const auto of = [this] (const char* what) { return sequencerName (selected()) + (pattern().rows() > 1 ? " T" + std::to_string (row() + 1) : isDomino() && menu == Menu::track ? (line() == 0 ? " Trg" : " Nts") : "") + " " + what; };
    const auto paged = [this, m] (const std::string& what) { return what + " " + std::to_string (menuPage % pagesOf (m) + 1) + "/" + std::to_string (pagesOf (m)); };
    switch (m)
    {
        case Menu::setup:       return of ("Setup");
        case Menu::track:       return of ("Track");
        case Menu::file:        return of ("File");
        case Menu::stepsAll:    return paged (isDomino() ? (line() == 0 ? "All Triggers" : "All Notes") : "All Steps");
        case Menu::stepHeld:    return paged ((isSaga() ? "Stage " : ! isDomino() ? "Step " : line() == 0 ? "Trigger " : "Note ") + std::to_string (firstHeld() + 1));
        case Menu::nudge:       return "Nudge";
        case Menu::groove:      return "Groove";
        case Menu::config:      return "Config";
        case Menu::recording:   return "Recording";
        case Menu::socket:      return socket < numCvs ? "CV " + std::to_string (socket + 1) : "Gate " + std::to_string (socket - numCvs + 1);
        case Menu::euclid:      return paged (of ("Gen"));
        case Menu::randomise:   return of ("Random");
        case Menu::wander:      return of ("Play");
        case Menu::arp:         return paged (of (arpIsOfSteps() ? "Step Arp" : "Key Arp"));
        case Menu::modLane:     return paged (sequencerName (selected()) + " Mod " + std::to_string (modLane + 1));
        case Menu::lfo:         return sequencerName (selected()) + " LFO " + std::to_string (menuPage % numLfos + 1);
        case Menu::inputs:      return "Ext Mod";
        case Menu::none:        break;
    }
    if (view == View::song || view == View::songPatterns)
        return "Song " + std::to_string (project.songOn + 1) + " " + sequencerName (selected()) + " Slot " + std::to_string (songColumn + 1);
    if (view == View::loop || view == View::perform)
        return view == View::loop ? of ("Loop") : "Perform";
    return view == View::keys ? "Keyboard" : view == View::mods ? sequencerName (selected()) + " Mod " + std::to_string (modLane + 1) + (anyHeld() ? " St " + std::to_string (firstHeld() + 1) : "") : "";
}

OxiOneSurface::Screen OxiOneSurface::screen() const
{
    const std::lock_guard guard (project.lock);
    Screen s;
    if (messageFor > 0)
        s.message = message;
    const auto all = knobs();
    s.isHome = menu == Menu::none && hasHomeKnobs();
    if (! s.isHome)
    {
        s.title = titleOf (menu);
        for (size_t i = 0; i < all.size(); ++i)
            s.fields.push_back ({ all[i].name, all[i].value, i >= 4, all.size() <= 4 || (lowerRow[i % 4] && i % 4 + 4 < all.size()) == (i >= 4) });
        return s;
    }
    const auto& p = pattern();
    char text[16];
    std::snprintf (text, sizeof (text), "%.1f", device.tempo());
    constexpr const char* sources[] = { "INT", "SONG", "MIDI", "CLK" };
    s.mode = std::string (modeNames[(int) p.getMode()]) + " " + percent (p.swing) + (follows ? " F" : "");
    s.source = device.syncSource() == 1 && ! device.followsSong() ? "INT" : sources[std::clamp (device.syncSource(), 0, 3)];
    s.tempo = text;
    s.pattern = view == View::load ? "LOAD" : view == View::save ? "SAVE" : view == View::sockets ? "CV GATE" : "Pattern " + std::to_string (project.slot[(size_t) selected()] + 1);
    s.division = isPlayer() ? "FILE" : divisions[std::min<int> (lead().division, numDivisions - 1)].name;
    if (isPlayer() && p.clip != nullptr && device.isRunning())
        s.division = percent (std::max (0, device.playingStep (selected(), 0)) * 100 / (p.clip->bars * pageSteps)); // how far it has got
    s.scale = p.leader != 0 ? "HARMON-" + sequencerName (p.leader - 1) : std::string (scales[std::min<int> (p.scale, numScales - 1)].name) + "-" + noteName (p.root);
    for (size_t i = 0; i < 4; ++i)
        s.bar[i] = all[i].name;
    return s;
}

OxiOneSurface::Colour OxiOneSurface::stepColour (int column, int padRow) const
{
    const auto& p = pattern();
    const bool many = p.rows() > 1;
    const int on = many ? rows - 1 - padRow : 0;
    const auto& t = p.tracks[(size_t) on];
    const int at = stepOf (column);
    const auto& s = p.steps[(size_t) on][(size_t) at];
    const auto sound = s.getSound();
    const bool inside = at >= t.first() && at < t.first() + t.length();
    const bool playing = device.isRunning() && device.playingStep (selected(), on) == at;
    const auto own = sequencerColour (selected());
    const auto lit = [&] (float by) -> Colour
    {
        if (isHeld (at) && (! many || on == row()))
            return white;
        const auto c = sound.muted || (many && t.muted) ? mutedPurple : shade (own, by * (0.55f + 0.45f * (float) sound.velocity / 127.0f));
        return playing ? shade (c, 1.6f) : inside ? c : shade (c, 0.35f);
    };
    if (isDown (keyInit) && at == t.first() && (! many || on == row())) return white;
    if (isDown (keyEnd) && at == t.first() + t.length() - 1 && (! many || on == row())) return white;

    if (many)
    {
        if (s.isOn())
            return lit (1.0f);
        if (column == 0 && on == row())
            return shade (yellow, 0.6f);
        return playing ? shade (white, 0.45f) : inside ? shade (own, 0.10f) : 0;
    }
    const auto notes = s.notes.get();
    const int note = noteOfRow (padRow);
    if (Notes::has (notes, note))
    {
        const bool goesOn = at > 0 && p.steps[0][(size_t) at - 1].getSound().gate >= gate::tie && Notes::has (p.steps[0][(size_t) at - 1].notes, note);
        return lit (goesOn ? 0.6f : 1.0f);
    }
    // Notes above and below what the pads show.
    if (padRow == 0 || padRow == rows - 1)
        for (int i = 0; i < Notes::count (notes); ++i)
        {
            const int n = Notes::at (notes, i);
            if (padRow == 0 && n > note) return shade (white, 0.7f);
            if (padRow == rows - 1 && n < note) return shade (red, 0.8f);
        }
    if (playing)
        return shade (white, 0.35f);
    const bool isRoot = (note - p.root) % 12 == 0;
    return inside ? shade (own, isRoot ? 0.16f : 0.07f) : 0;
}

OxiOneSurface::Colour OxiOneSurface::padColour (int column, int padRow) const
{
    const std::lock_guard guard (project.lock);
    const auto own = sequencerColour (selected());
    if (follows && device.isRunning() && view != View::mods && view != View::load && view != View::save && view < View::sockets)
        if (const int now = device.playingStep (selected(), line()); now >= 0)
            const_cast<OxiOneSurface*> (this)->page = now / pageSteps;
    switch (view)
    {
        case View::steps: return isMatrix() ? matrixColour (column, padRow) : isTune() ? tuneColour (column, padRow) : hasStages() ? stageColour (column, padRow) : isPlayer() ? clipColour (column, padRow) : stepColour (column, padRow);
        case View::lane:
        {
            const int kind = laneOn(), v = laneValue (laneNow(), kind, column), level = rows - 1 - padRow;
            const auto& of = laneInfos[(size_t) kind];
            const bool centred = of.barFrom < 0; // its bars grow from nought
            const int zero = centred ? -of.barFrom / of.barStep : 0, now = std::clamp ((v - of.barFrom + of.barStep / 2) / of.barStep, 0, rows - 1);
            const bool lit = level >= std::min (zero, now) && level <= std::max (zero, now);
            const bool inside = column >= laneNow().first() && column < laneNow().first() + laneNow().length();
            const bool playing = device.isRunning() && project.lanesAt[(size_t) selected()][(size_t) line()][(size_t) kind] == column;
            const auto c = lit ? laneColour (kind, v == of.usual ? of.barFrom + of.barStep * (rows - 1) : v) : shade (own, 0.05f);
            return playing && lit ? shade (c, 1.5f) : inside ? c : shade (c, 0.3f);
        }
        case View::mods: return modColour (column, padRow);
        case View::song:
        case View::songPatterns: return songColour (column, padRow);
        case View::loop:         return loopColour (column, padRow);
        case View::perform:      return performColour (column, padRow);
        case View::keys:
        {
            if (isChords() && (column >= 12 || padRow == 0))
                return chordPadColour (column, padRow);
            if (column == 12)
                return project.roll == padRow + 1 ? white : shade (white, 0.12f);
            if (column >= 12)
                return 0;
            const int note = (keyOctave + rows - 1 - padRow) * 12 + column;
            if (note > 127)
                return 0;
            if (note == playedNote)
                return white;
            if (Notes::has (notesNow(), note))
                return shade (0x40ff70, 0.8f);
            return (note - pattern().root) % 12 == 0 ? own : scale().has (note) ? shade (own, 0.35f) : shade (red, 0.18f);
        }
        case View::load:
        case View::save:
        {
            const bool has = project.saved[(size_t) padRow][(size_t) column] != nullptr, now = project.slot[(size_t) padRow] == column;
            const auto c = sequencerColour (padRow);
            if (now)
                return project.playing.isWaiting ((size_t) padRow) ? yellow : white;
            return shade (c, has ? 0.9f : 0.08f);
        }
        case View::sockets:
        {
            const int from = column < numCvs ? project.cvs[(size_t) column].sequencer : project.gates[(size_t) (column - numCvs)].sequencer;
            const auto c = sequencerColour (padRow);
            return from == padRow + 1 ? (column == socket ? shade (c, 1.4f) : c) : shade (c, 0.06f);
        }
        default: break;
    }
    // Bars.
    const auto& s = step (stepOf (column));
    if (! s.isOn())
        return 0;
    const auto sound = s.getSound();
    const int level = view == View::velocity ? std::max (1, sound.velocity / 16 + (sound.velocity % 16 >= 8 ? 1 : 0)) : view == View::gates ? (sound.gate >= gate::tie ? rows : std::clamp ((sound.gate + 7) / 14, 1, rows - 1)) : std::min (sound.repeats, rows);
    if (rows - padRow > std::min (level, rows))
        return shade (own, 0.06f);
    const bool playing = device.isRunning() && device.playingStep (selected(), line()) == stepOf (column);
    return playing ? shade (own, 1.6f) : view == View::gates && level == rows ? orange : own;
}

OxiOneSurface::Light OxiOneSurface::keyLight (Key k) const
{
    const std::lock_guard guard (project.lock);
    const auto when = [] (bool on) { return on ? Light::on : Light::dim; };
    if (k >= keySeq1)
        return k - keySeq1 == selected() ? Light::on : device.isMuted (k - keySeq1) ? Light::off : Light::dim;
    if (isDown (keyShift) && k != keyShift && k != keyBack)
        return Light::shifted;
    switch (k)
    {
        case keyKeyboard: return when (view == View::keys);
        case keyArranger: return project.songIsArmed ? Light::shifted : when (view == View::song || view == View::songPatterns);
        case keyPerf:     return when (view == View::perform);
        case keyInit:
        case keyEnd:      return when (isDown (k) || project.loops[(size_t) selected()][(size_t) line()].isOn);
        case keyFlow:     return when (isDown (k) || menu == Menu::groove);
        case keyLoad:     return when (view == View::load || snapshot != nullptr);
        case keySave:     return when (view == View::save);
        case keyTrack:    return when (menu == Menu::track);
        case keyMod:      return when (view == View::mods || menu == Menu::inputs);
        case keyLfo:      return when (menu == Menu::lfo);
        case keyArp:      return when (project.latch || menu == Menu::arp || (arpIsOfSteps() ? pattern().gridArp.type : pattern().keyArp.type) != 0);
        case keyGen:      return when (view == View::sockets || menu == Menu::euclid);
        case keyRandom:   return when (menu == Menu::randomise || menu == Menu::wander);
        case keyStep:     return when (menu == Menu::stepsAll || menu == Menu::stepHeld);
        case keyPlay:     return when (device.isRunning());
        case keyRec:      return when (project.recording || project.stepRecording);
        case key16: case key32: case key48: case key64: return when (page % 4 == k - key16);
        case keyShift:    return isDown (k) ? Light::on : Light::dim;
        default:          return when (isDown (k));
    }
}

std::string OxiOneSurface::keyHint (Key k) const
{
    if (k >= keySeq1)
    {
        const std::lock_guard guard (project.lock);
        const int s = k - keySeq1;
        return "SEQUENCER " + std::to_string (s + 1) + ": " + modeNames[(int) pattern (s).getMode()] + ", MIDI channel " + std::to_string (pattern (s).tracks[0].channel + 1)
             + (device.isMuted (s) ? ", muted" : "") + ".  Click: show it.  SHIFT: its settings and mode.  MUTE: mutes it";
    }
    switch (k)
    {
        case keyBack:     return "BACK: out of a page, back to the steps, everything let go; again: loops, fills and turned steps off.  SHIFT: CONFIG, sync and clock";
        case keyArranger: return "ARRANGER: the song, a row of slots for each sequencer.  SHIFT: the song on or off; it plays from the next PLAY, or at once";
        case keyKeyboard: return "KEYBOARD: the pads are keys, a semitone a column, an octave a row.  SHIFT: PREVIEW, hear a note as it is placed";
        case keyArp:      return "ARPEGGIATOR: plays the keys held one by one while the sequencer runs; from the steps of POLY and CHRD, their chords.  SHIFT: HOLD, keys stay down";
        case keyShift:    return "SHIFT: the next key does what is printed in blue; the knobs are tempo, swing, scale and root. The keyboard's Shift key works too";
        case keyLoad:     return "LOAD: the pads are the patterns, a row for each sequencer; one that is chosen while it plays waits for its moment.  Right-click, then SAVE: a snapshot, and LOAD brings it back.  SHIFT: the saved one again";
        case keyCopy:     return "COPY, then a step, a page or a sequencer.  SHIFT: DUPLICATE, the sequence twice over";
        case keyUndo:     return "UNDO, up to fifteen times.  SHIFT: REDO";
        case keySave:     return "SAVE: choose the place for a pattern (SHIFT and a place: clear it).  SHIFT: all eight into their own";
        case keyPaste:    return "PASTE, then a step, a page or a sequencer.  SHIFT: CLEAR the sequence, or the track";
        case keyRandom:   return "RANDOM: the pattern is played a little differently each time, and stays as it is.  SHIFT: write a new one; push the last knob for another";
        case keyInit:     return "INIT, then the first step.  INIT and END: a loop, then its first and last step.  SHIFT: twice as fast";
        case keyEnd:      return "END, then the last step.  With INIT: a loop.  SHIFT: half as fast";
        case keyPage:     return "PAGE: on to the next page of a step's settings.  SHIFT: EXPAND, twice the steps for the same music";
        case keyLfo:      return "LFO: two waves that move something of this sequencer or a controller; PAGE for the second.  SHIFT: CONDENSE, half the steps for the same music";
        case keyTrack:    return "TRACK: direction, division, octave.  SHIFT: FOLLOW, the page goes with the play head";
        case keyStep:     return "STEP: settings of every step at once. For one step, right-click its pad.  SHIFT: the chords, in CHRD";
        case key16:       return "Steps 1 to 16; again: 65 to 80.  SHIFT: one step earlier";
        case key32:       return "Steps 17 to 32; again: 81 to 96.  SHIFT: a note higher";
        case key48:       return "Steps 33 to 48; again: 97 to 112.  SHIFT: a note lower";
        case key64:       return "Steps 49 to 64; again: 113 to 128.  SHIFT: one step later";
        case keyStop:     return "STOP, and end every note.  SHIFT: CONFIG, where Sync says what it follows";
        case keyRec:      return "RECORD what is played on the pads or over MIDI.  Right-click: step by step.  SHIFT: its settings";
        case keyPlay:     return "PLAY. In a song it plays while the song does.  SHIFT: TAP the tempo";
        case keyPerf:     return "PERFORM: a row for each sequencer: mute, transpose, fills and loops.  SHIFT: load a MIDI file into this one";
        case keyMod:      return "MODULATION: eight lanes of values, drawn on the pads (SHIFT: below nought). A knob pushed chooses its lane; PAGE says what the lane moves.  SHIFT: what CV IN 1 and 2 move";
        case keyGen:      return "GENERATOR: pulses spread evenly over a length, written into the pattern as the knobs turn; PAGE for more.  SHIFT: CV GATE, which sequencer each socket plays";
        case keyFlow:     return "FLOW: while it is on, steps set to FLOW play. A pad pressed with it on makes one.  SHIFT: GROOVE, a feel for all eight";
        case keyMute:     return "MUTE, then sequencers, steps or a track's first pad.  SHIFT: NUDGE, each sequencer early or late";
        default:          return {};
    }
}

std::string OxiOneSurface::padHint (int column, int padRow) const
{
    const std::lock_guard guard (project.lock);
    switch (view)
    {
        case View::keys:
            if (isChords() && (column >= 12 || padRow == 0))
                return chordPadHint (column, padRow);
            if (column == 12)
                return std::string ("ROLL ") + rollRates[(size_t) padRow].name + ": the keys held play over and over while the sequencer runs, if the arpeggiator is off";
            return column < 12 ? noteName (std::min (127, (keyOctave + rows - 1 - padRow) * 12 + column)) : std::string();
        case View::load:    return "LOAD " + sequencerName (padRow) + ", pattern " + std::to_string (column + 1) + (project.saved[(size_t) padRow][(size_t) column] ? "" : " (empty)");
        case View::save:    return "SAVE " + sequencerName (padRow) + " as pattern " + std::to_string (column + 1) + ".  SHIFT: clear it";
        case View::sockets: return (column < numCvs ? "CV " + std::to_string (column + 1) : "GATE " + std::to_string (column - numCvs + 1)) + " from " + sequencerName (padRow);
        default: break;
    }
    if (view == View::song || view == View::songPatterns)
        return songHint (column, padRow);
    if (view == View::perform)
        return performHint (column, padRow);
    if (view == View::loop)
        return "Step " + std::to_string (stepOf (column) + 1) + ".  Click the first step of the loop and then the last; BACK leaves it going; INIT and END again: off";
    if (view == View::mods)
        return "Step " + std::to_string (stepOf (column) + 1) + ", Mod " + std::to_string (modLane + 1) + " " + signedText (modNow().steps[(size_t) stepOf (column)]) + ".  Click or drag to draw; SHIFT first: downwards; right-click: hold it, and the knobs set it";
    if (view == View::lane)
        return "Step " + std::to_string (column + 1) + ", " + laneInfos[(size_t) laneOn()].name + " " + laneText (laneOn(), laneValue (laneNow(), laneOn(), column)) + ".  Click or drag to draw; BACK: the matrix again";
    if (view == View::steps && isMatrix())
        return matrixHint (column, padRow);
    if (view == View::steps && isTune())
        return tuneHint (column, padRow);
    if (isPlayer())
        return clipHint();
    if (view == View::steps && hasStages())
        return stageHint (column, padRow);
    const bool many = pattern().rows() > 1;
    const int on = many ? rows - 1 - padRow : 0, at = stepOf (column);
    const auto& s = pattern().steps[(size_t) on][(size_t) at];
    std::string text = "Step " + std::to_string (at + 1);
    if (many)
        text += ", track " + std::to_string (on + 1) + ", " + noteName (pattern().tracks[(size_t) on].note);
    else if (view == View::steps)
        text += ", " + noteName (noteOfRow (padRow));
    if (s.isOn())
    {
        const auto w = s.getSound();
        text += ": velocity " + std::to_string (w.velocity) + ", gate " + gateText (w.gate) + ", plays " + whenText (w.trig);
    }
    return text + (view == View::steps ? ".  Click: on or off; drag: tie; right-click: hold it, and the knobs set it" : ".  Click or drag to draw");
}
} // namespace omega::oxione
