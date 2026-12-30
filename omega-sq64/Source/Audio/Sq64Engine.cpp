#include "Audio/Sq64Engine.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace omega::sq64
{
namespace
{
constexpr double hair = 1.0e-7; // beats: two times closer than this are the same
constexpr int startNote = 60;   // of a step that has none and nothing before it
constexpr int keysFrom = 48;    // the keyboard's lowest C, which transposes by nothing

int lowest (std::uint64_t notes) noexcept
{
    int low = 127;
    for (int i = 0; i < NoteSet::count (notes); ++i)
        low = std::min (low, NoteSet::at (notes, i));
    return low;
}
// The n-th note from the bottom.
int inOrder (std::uint64_t notes, int n) noexcept
{
    for (; n > 0; --n)
        notes = NoteSet::without (notes, lowest (notes));
    return lowest (notes);
}
double curved (Shape shape, double part) noexcept
{
    switch (shape)
    {
        case Shape::log: return 1.0 - (1.0 - part) * (1.0 - part) * (1.0 - part);
        case Shape::exp: return part * part * part;
        default:         return part;
    }
}
int bitCount (std::uint64_t w) noexcept { int n = 0; for (; w != 0; w &= w - 1) ++n; return n; }
int bitAt (std::uint64_t w, int n) noexcept
{
    for (; n > 0; --n)
        w &= w - 1;
    int at = 0;
    while (at < 63 && ! (w >> at & 1))
        ++at;
    return at;
}
// FILL plays that share of the steps that are off, always the same ones.
bool fills (const Pattern& p, int step, int line) noexcept
{
    if (p.fill == 0)
        return false;
    int off = 0, before = 0;
    const float own = luck (step, line, 7);
    for (int i = 0; i < p.numSteps(); ++i)
        if (! p.steps[(size_t) i].isOn())
        {
            ++off;
            before += luck (i, line, 7) < own ? 1 : 0;
        }
    return before < (off * p.fill + 50) / 100;
}
} // namespace

PatchBay Sq64Engine::makePatchBay()
{
    std::vector<JackDef> outputs;
    for (const char* track : { "A", "B", "C" })
    {
        const std::string t = track;
        outputs.push_back ({ "mod" + t, t + " MOD", JackKind::cv });
        outputs.push_back ({ "pitch" + t, t + " PITCH", JackKind::cv });
        outputs.push_back ({ "gate" + t, t + " GATE", JackKind::gate });
    }
    for (int i = 1; i <= 8; ++i)
        outputs.push_back ({ "trig" + std::to_string (i), "D " + std::to_string (i), JackKind::gate });
    outputs.push_back ({ "syncOut", "SYNC OUT", JackKind::clock });
    return { std::move (outputs), { { "syncIn", "SYNC IN", JackKind::clock } } };
}

Sq64Engine::Sq64Engine (Project& p, Listener& l) : project (p), listener (l), bay (makePatchBay()) { prepare (96000.0); }

void Sq64Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    clock.prepare (sampleRate);
    lines = {};
    lanes = {};
    handKeys.fill ({});
    sounding.reset();
    controlNote = -1;
    beat = 0.0;
    projectAt = -1.0;
    controlIn = 0;
}

void Sq64Engine::beginBlock (const Settings& s)
{
    settings = s;
    clock.setSource (s.source, syncRates[std::clamp<size_t> (project.globals.syncIn, 1, syncRates.size() - 1)], s.hasHost);
    if (project.shelf.hasNew (0) && (project.shelf.newIsUrgent (0) || ! isRunning()))
    {
        projectAt = beat;
        takeProject (true);
    }

    Action a;
    while (project.actions.pop (a))
    {
        const int line = std::min<int> (a.line, numLines - 1);
        switch (a.what)
        {
            case Action::noteOn:  keyDown (line, a.first & 127, std::max<int> (1, a.second & 127)); break;
            case Action::noteOff: keyUp (line, a.first & 127); break;
            case Action::allOff:  allNotesOff(); endAll (true); break;
            case Action::controlNote: playControl (a.line & 15, a.first & 127, a.second & 127); break;
            case Action::control: listener.controllerChanged ((a.line & 15) + 1, a.first & 127, a.second & 127); break;
            case Action::playPattern:
                lines[(size_t) line].wanted = a.first & (numPatterns - 1);
                lines[(size_t) line].wantedAt = launchMoment (line, project.launch);
                break;
            case Action::playSlot:
                if (auto& lane = lanes[(size_t) std::min<int> (a.line, drumTrack)]; a.first < content().lengthOf (std::min<int> (a.line, drumTrack)))
                {
                    lane.asked = a.first;
                    lane.askedAt = launchMoment (std::min<int> (a.line, drumTrack), project.slotLaunch);
                }
                break;
            case Action::resync:
            {
                auto& l = lines[(size_t) line];
                l.origin = l.step < 0 ? beat : std::max (beat, l.startedAt + l.stepBeats);
                l.loops = false;
                place (line);
                break;
            }
            default: break;
        }
    }

    // What has been changed in the patterns moves the lines to where they now belong.
    for (int t = 0; t < numTracks; ++t)
        if (auto& lane = lanes[(size_t) t]; lane.slot >= 0 && lane.slot < content().lengthOf (t))
            lane.until = lane.from + content().beatsOf (t, content().chains[(size_t) t][(size_t) lane.slot] - 1);
    const double was = cycle;
    findCycle();
    for (int i = 0; i < numLines; ++i)
        if (const auto& p = now (i); std::abs (was - cycle) > hair || p.stepBeats() != lines[(size_t) i].stepBeats || p.round() != lines[(size_t) i].round)
            place (i);
}

void Sq64Engine::toStart()
{
    endAll();
    clock.toStart();
    beat = 0.0;
    for (auto& l : lines)
        l.origin = 0.0;
    lanes = {};
    placeAll();
}

// ---- Time

int Sq64Engine::patternOf (int line) const noexcept
{
    const auto& c = content();
    const int t = trackOf (line), slot = lanes[(size_t) t].slot;
    if (slot >= 0)
        if (const int p = c.chains[(size_t) t][(size_t) slot]; p > 0)
            return std::min (p, numPatterns) - 1;
    return std::min<int> (c.chosen[(size_t) line], numPatterns - 1);
}

void Sq64Engine::findCycle() noexcept
{
    double longest = 0.0;
    for (int i = 0; i < numLines; ++i)
        if (const auto& p = now (i); p.isFree == 0)
            longest = std::max (longest, p.roundBeats());
    cycle = longest > 0.0 ? longest : 4.0;
}

// Every pattern begins again with the longest one, in the middle of its own if need be, unless it is free of the others.
Sq64Engine::Spot Sq64Engine::spotOf (const Line& l, const Pattern& p, std::int64_t count) const noexcept
{
    const double each = p.stepBeats();
    if (p.isFree != 0 || p.roundBeats() > cycle - hair)
        return { l.origin + (double) count * each, count, count % p.round() };
    const auto inCycle = (std::int64_t) std::ceil (cycle / each - 1.0e-6), whole = (inCycle + p.round() - 1) / p.round() * p.round();
    const auto cycles = count / inCycle, at = count % inCycle;
    return { l.origin + (double) cycles * cycle + (double) at * each, cycles * whole + at, at };
}

double Sq64Engine::timeOf (int line, std::int64_t count) const noexcept
{
    const auto& l = lines[(size_t) line];
    const auto& p = now (line);
    if (l.loops)
        return l.loopFrom + (double) count * p.stepBeats() / loopRates::all[(size_t) l.loopRate].speed;
    const auto spot = spotOf (l, p, count);
    double late = p.steps[(size_t) p.at (spot.count, line)].getSound().offset * 0.01;
    if (spot.inCycle & 1)
        late += (std::clamp (p.swing != 0 ? (double) p.swing : settings.swing, 25.0, 75.0) - 50.0) * 0.02;
    const double time = spot.time + std::clamp (late, -0.95, 0.95) * p.stepBeats();
    return count == 0 ? std::max (l.origin, time) : time; // the first has nowhere earlier to go
}

int Sq64Engine::stepIn (int line, std::int64_t count) const noexcept
{
    const auto& l = lines[(size_t) line];
    const auto& p = now (line);
    if (! l.loops)
        return p.at (spotOf (l, p, count).count, line);
    const auto& loop = project.loops[(size_t) line];
    const auto steps = loop.steps.get();
    const int n = std::max (1, bitCount (steps));
    const bool byLuck = luck (count, line, 20) * 100.0f < (float) loop.luck;
    return bitAt (steps, byLuck ? std::min (n - 1, (int) (luck (count, line, 21) * (float) n)) : (int) (count % n));
}

// Puts a line at the first step that is still to come.
void Sq64Engine::place (int line) noexcept
{
    auto& l = lines[(size_t) line];
    const auto& p = now (line);
    if (beat < l.origin - 0.5 * p.roundBeats() - 1.0)
        l.origin = lanes[(size_t) trackOf (line)].slot >= 0 ? lanes[(size_t) trackOf (line)].from : 0.0; // the song has gone back to before it was moved
    l.stepBeats = p.stepBeats();
    l.round = p.round();
    l.sliceAt = forever;
    l.skip = -1;
    if (l.loops)
    {
        const double each = l.stepBeats / loopRates::all[(size_t) l.loopRate].speed;
        l.count = std::max<std::int64_t> (0, (std::int64_t) std::ceil ((beat - l.loopFrom) / each - 1.0e-6));
        l.at = timeOf (line, l.count);
        return;
    }
    const double passed = std::max (0.0, beat - l.origin);
    if (p.isFree != 0 || p.roundBeats() > cycle - hair)
        l.count = (std::int64_t) std::floor (passed / l.stepBeats);
    else
    {
        const auto cycles = (std::int64_t) std::floor (passed / cycle), inCycle = (std::int64_t) std::ceil (cycle / l.stepBeats - 1.0e-6);
        l.count = cycles * inCycle + std::min (inCycle - 1, (std::int64_t) std::floor ((passed - (double) cycles * cycle) / l.stepBeats));
    }
    l.count = std::max<std::int64_t> (0, l.count - 2);
    while ((l.at = timeOf (line, l.count)) < beat - hair)
        ++l.count;
    // The step it is in the middle of, though it is not heard until the next.
    l.step = l.count > 0 && isRunning() ? stepIn (line, l.count - 1) : -1;
    l.startedAt = l.count > 0 ? spotOf (l, p, l.count - 1).time : l.origin;
}

void Sq64Engine::placeAll() noexcept
{
    for (int t = 0; t < numTracks; ++t)
        placeChain (t);
    findCycle();
    for (int i = 0; i < numLines; ++i)
    {
        lines[(size_t) i].loops = false; // it joins its loop again at its next step
        place (i);
    }
}

double Sq64Engine::launchMoment (int line, int at) const noexcept
{
    if (! isRunning() || at == launchAt::atOnce)
        return beat;
    double every = at == launchAt::beat ? 1.0 : 4.0, from = 0.0;
    if (at == launchAt::patternEnd)
    {
        const int t = trackOf (line);
        if (const auto& lane = lanes[(size_t) t]; lane.slot >= 0)
            return lane.until;
        every = t == drumTrack ? 0.0 : now (line).roundBeats();
        if (t == drumTrack) // all the drums change together, with the longest of them
            for (int i = drumTrack; i < numLines; ++i)
                every = std::max (every, now (i).roundBeats());
        from = lines[(size_t) line].origin;
    }
    return from + std::ceil ((beat - from) / every - 1.0e-6) * every;
}

// ---- Patterns, chains and projects

void Sq64Engine::takeWanted (int line)
{
    auto& l = lines[(size_t) line];
    if (l.wanted < 0 || (isRunning() && beat < l.wantedAt - hair))
        return;
    content().chosen[(size_t) line] = (std::uint8_t) std::exchange (l.wanted, -1);
    if (lanes[(size_t) trackOf (line)].slot >= 0)
        return; // the chain plays; it comes after that
    l.origin = isRunning() ? l.wantedAt : 0.0;
    l.loops = false;
    endTied (line);
    findCycle();
    place (line);
}

// Puts a track into the slot of its chain that plays at this moment: from the song's beginning, or from the slot asked for last.
void Sq64Engine::placeChain (int t) noexcept
{
    auto& lane = lanes[(size_t) t];
    const auto& c = content();
    const int slots = c.lengthOf (t);
    const bool was = lane.slot >= 0;
    if (c.isChained[(size_t) t] == 0 || slots == 0 || ! isRunning())
    {
        lane = {};
        project.slotOn[(size_t) t] = project.slotNext[(size_t) t] = -1;
        if (was)
            for (int i = t; i < (t == drumTrack ? numLines : t + 1); ++i)
                lines[(size_t) i].origin = 0.0;
        return;
    }
    if (lane.startSlot < 0 || lane.startSlot >= slots || beat < lane.startFrom - hair)
    {
        lane.startSlot = 0;
        lane.startFrom = 0.0;
    }
    // Whole rounds of the chain first, so that a place far into the song is found as quickly as one near its beginning.
    const auto beatsIn = [&c, t] (int slot) { return std::max (1.0 / 16.0, c.beatsOf (t, std::min<int> (c.chains[(size_t) t][(size_t) slot], numPatterns) - 1)); };
    double round = 0.0;
    for (int i = 0; i < slots; ++i)
        round += beatsIn (i);
    lane.slot = lane.startSlot;
    lane.from = lane.startFrom + std::max (0.0, std::floor ((beat - lane.startFrom) / round + 1.0e-9)) * round;
    for (int guard = 0; guard <= slots; ++guard)
    {
        lane.until = lane.from + beatsIn (lane.slot);
        if (beat < lane.until - hair)
            break;
        lane.from = lane.until;
        lane.slot = (lane.slot + 1) % slots;
    }
    for (int i = t; i < (t == drumTrack ? numLines : t + 1); ++i)
        lines[(size_t) i].origin = lane.from;
    project.slotOn[(size_t) t] = (std::int8_t) lane.slot;
    project.slotNext[(size_t) t] = -1;
}

void Sq64Engine::runChain (int t)
{
    auto& lane = lanes[(size_t) t];
    const bool isOn = content().isChained[(size_t) t] != 0 && content().lengthOf (t) > 0;
    const int last = t == drumTrack ? numLines : t + 1;
    if (! isOn && lane.slot < 0)
        return;
    if (isOn && lane.slot >= 0 && lane.slot < content().lengthOf (t))
    {
        const double until = lane.asked >= 0 ? std::min (lane.askedAt, lane.until) : lane.until;
        project.slotNext[(size_t) t] = (std::int8_t) lane.asked;
        if (beat < until - hair)
            return;
        lane.startSlot = lane.asked >= 0 ? lane.asked : (lane.slot + 1) % content().lengthOf (t);
        lane.startFrom = until;
        lane.asked = -1;
    }
    else if (isOn && lane.startSlot < 0) // just switched on: with the track's next round
    {
        const double at = launchMoment (t, launchAt::patternEnd);
        if (beat < at - hair)
            return;
        lane.startSlot = 0;
        lane.startFrom = at;
    }
    placeChain (t);
    findCycle();
    for (int i = t; i < last; ++i)
    {
        lines[(size_t) i].loops = false;
        place (i);
    }
}

// Another project comes with the next bar and begins there, or at once while nothing plays. A sound or a saved state comes
// at once and plays on from the song's place, as if it had been there from the beginning.
void Sq64Engine::takeProject (bool inTheSongsPlace)
{
    if (! project.shelf.hasNew (0))
    {
        projectAt = -1.0;
        return;
    }
    if (projectAt < 0.0 || projectAt > std::ceil (beat / 4.0 - 1.0e-6) * 4.0 + hair)
        projectAt = std::ceil (beat / 4.0 - 1.0e-6) * 4.0;
    if (beat < projectAt - hair || ! project.shelf.take (0))
        return;
    endAll();
    lanes = {};
    for (auto& l : lines)
    {
        l.origin = isRunning() && ! inTheSongsPlace ? projectAt : 0.0;
        l.wanted = -1;
        l.lastNotes = 0;
    }
    projectAt = -1.0;
    placeAll();
}

// A loop begins with the step that comes next, and lets the line go where it would have been, or on from where it is.
void Sq64Engine::watchLoop (int line)
{
    auto& l = lines[(size_t) line];
    const auto& loop = project.loops[(size_t) line];
    const bool isOn = loop.steps != 0;
    const int rate = std::min<int> (loop.rate, (int) loopRates::all.size() - 1);
    if (! isOn && ! l.loops)
        return;
    if (isOn && (! l.loops || rate != l.loopRate))
    {
        l.loops = true;
        l.loopRate = rate;
        l.loopFrom = beat;
        l.count = 0;
        l.at = beat;
    }
    else if (! isOn)
    {
        l.loops = false;
        if (loop.goesOnFromThere != 0 && l.step >= 0)
        {
            const auto& p = now (line);
            const int next = p.isReversed != 0 ? p.numSteps() - 1 - (l.step - 1) : l.step + 1;
            l.origin = beat - (double) (next % p.numSteps()) * p.stepBeats();
        }
        place (line);
    }
}

// ---- Steps

void Sq64Engine::play (int line)
{
    auto& l = lines[(size_t) line];
    // Everything due by now, the earliest first; at the same moment ends come before what begins.
    for (int guard = 0; guard < 64; ++guard)
    {
        double when = beat + hair;
        int what = 0;
        Voice* ending = nullptr;
        if (l.at <= when)      { when = l.at; what = 1; }
        if (l.sliceAt < when)  { when = l.sliceAt; what = 2; }
        for (auto& v : l.voices)
            if (v.note >= 0 && ! v.byHand && ! v.ties && v.until <= when + hair)
            {
                when = v.until - hair;
                ending = &v;
            }
        if (ending != nullptr)
            end (*ending);
        else if (what == 2)
            strike (line, l.sliceAt);
        else if (what == 1)
        {
            watchLoop (line);
            if (l.at <= beat + hair)
                beginStep (line);
        }
        else
            break;
    }
}

int Sq64Engine::modOf (int line, const Step& step, std::int64_t count) const noexcept
{
    const auto s = step.getSound();
    if (s.modLuck == 0 || luck (count, line, 11) * 100.0f >= (float) s.modLuck)
        return s.mod;
    return std::clamp (s.mod + (int) std::lround ((luck (count, line, 12) * 2.0f - 1.0f) * (float) s.modRange * 0.01f * (float) Sound::modUnits), 0, Sound::modUnits);
}

void Sq64Engine::setMod (int line, int step)
{
    auto& l = lines[(size_t) line];
    const auto& p = now (line);
    l.mod = modOf (line, p.steps[(size_t) step], l.count);
    l.modTo = p.modShape == 0 ? l.mod : modOf (line, p.steps[(size_t) stepIn (line, l.count + 1)], l.count + 1);
}

double Sq64Engine::modNow (const Line& l, const Pattern& p) const noexcept
{
    if (l.mod == l.modTo || p.modShape == 0)
        return l.mod;
    const double part = std::clamp ((beat - l.startedAt) / l.stepBeats, 0.0, 1.0);
    return l.mod + (l.modTo - l.mod) * curved ((ModShape) p.modShape.get() == ModShape::exp ? Shape::exp : Shape::linear, part);
}

void Sq64Engine::beginStep (int line)
{
    auto& l = lines[(size_t) line];
    const auto& p = now (line);
    const auto count = l.count;
    const auto spot = spotOf (l, p, count);
    const std::int64_t whole = l.loops ? count : spot.count;
    const int at = stepIn (line, count);
    const double time = l.at;
    const auto& step = p.steps[(size_t) at];
    const auto s = step.getSound();
    const bool wasByHand = std::exchange (l.skip, -1) == count;
    l.step = at;
    l.startedAt = l.loops ? time : spot.time;
    l.sliceAt = forever;
    setMod (line, at);
    ++l.count;
    l.at = timeOf (line, l.count);
    if (l.at < time)
        l.at = time; // a step that is early may not come before the one it follows

    const auto round = l.loops ? count / std::max (1, bitCount (project.loops[(size_t) line].steps)) : whole / p.round();
    const bool isFill = ! s.isOn && fills (p, at, line);
    const bool isPlayedOver = l.keysHeld > 0 && line < numMelody && (KeysDo) project.globals.keysDo.get() == KeysDo::overwrite;
    if (settings.muted[(size_t) line] || wasByHand || isPlayedOver || (int) project.stepLine == line
        || ! (isFill || (s.isOn && when::passes (s.plays, { round, luck (whole, line, 3), false, false }))))
    {
        endTied (line);
        l.slideNext = 0.0;
        return;
    }

    if (line >= numMelody)
        l.notes = NoteSet::only (project.globals.drums[(size_t) (line - numMelody)].note);
    else
    {
        auto notes = step.getNotes();
        if (notes == 0)
            notes = l.lastNotes != 0 ? l.lastNotes : NoteSet::only (startNote);
        l.lastNotes = notes;
        const auto scale = p.scaleOnRoot();
        const int by = project.transposed[(size_t) line];
        l.notes = NoteSet::each (notes, [&] (int n) { return std::clamp (scale.snapped (n + by), 0, 127); });
        if ((Voicing) p.voicing.get() == Voicing::mono)
            l.notes = NoteSet::only (lowest (l.notes));
    }
    l.sound = s;
    l.slice = 0;
    const bool isArp = line < numMelody && (Voicing) p.voicing.get() == Voicing::arp;
    l.numSlices = slices::number (s.slice);
    if (isArp && l.numSlices == 1)
        l.numSlices = std::clamp<int> (p.arpRate, 1, 4);
    l.arpFrom = whole * l.numSlices;
    strike (line, time);
}

// One slice of the step it is on, or all of it.
void Sq64Engine::strike (int line, double at)
{
    auto& l = lines[(size_t) line];
    const auto& p = now (line);
    const double beats = l.loops ? l.stepBeats / loopRates::all[(size_t) l.loopRate].speed : l.stepBeats, each = beats / l.numSlices;
    const bool isLast = l.slice == l.numSlices - 1, ties = gates::isTied (l.sound.gate) && isLast;
    const double until = ties ? forever : at + each * std::clamp (l.sound.gate * 0.01, 0.02, 1.0);

    auto notes = l.notes;
    if (line < numMelody && (Voicing) p.voicing.get() == Voicing::arp)
        notes = NoteSet::only (inOrder (notes, (int) ((l.arpFrom + l.slice) % std::max (1, NoteSet::count (notes)))));

    // What the slices make of the loudness: towards, or from, a quarter of it.
    double loud = 1.0;
    if (const auto kind = slices::kind (l.sound.slice); l.numSlices > 1 && kind != slices::flat)
    {
        const double part = (double) l.slice / (l.numSlices - 1);
        loud = 1.0 - 0.75 * (kind == slices::down ? part : 1.0 - part);
    }
    const int own = p.modGoes == byVelocity ? (l.mod + 1) / 2 : 100;
    const int velocity = std::clamp ((int) std::lround (own * loud), 1, 127);

    // Notes that were tied to this step ring on; the others give way once the new ones have begun, so there is no gap.
    bool wasTied = false;
    std::uint64_t ringing = 0;
    for (auto& v : l.voices)
        if (v.note >= 0 && v.ties && ! v.byHand)
        {
            wasTied = true;
            if (NoteSet::has (notes, v.note))
            {
                ringing = NoteSet::with (ringing, v.note, mostNotes);
                v.ties = ties;
                v.until = until;
            }
        }
    if (! wasTied)
        ++l.strikes;
    for (int i = 0; i < NoteSet::count (notes); ++i)
        if (const int n = NoteSet::at (notes, i); ! NoteSet::has (ringing, n))
            start (line, n, velocity, until, ties);
    for (auto& v : l.voices)
        if (v.note >= 0 && v.ties && ! v.byHand && ! NoteSet::has (notes, v.note))
            end (v);

    l.pitchFrom = l.pitch;
    l.pitchTo = (float) lowest (notes);
    l.slideFrom = at;
    l.slideBeats = wasTied && l.slice == 0 ? l.slideNext : 0.0;
    if (isLast)
        l.slideNext = gates::slideOf (l.sound.gate) * 0.01 * beats;
    ++l.slice;
    l.sliceAt = isLast ? forever : at + each;
}

// ---- Notes

Sq64Engine::Voice& Sq64Engine::freeVoice (Line& l)
{
    auto* oldest = &l.voices[0];
    for (auto& v : l.voices)
    {
        if (v.note < 0)
            return v;
        if (v.since < oldest->since)
            oldest = &v;
    }
    end (*oldest);
    return *oldest;
}

void Sq64Engine::start (int line, int note, int velocity, double until, bool ties, bool byHand)
{
    auto& l = lines[(size_t) line];
    auto& v = freeVoice (l);
    v = { note, channelOf (line), until, ties, byHand, ++l.voicesInAll };
    sounding.start (v.channel, note, [&] (bool on) { listener.noteChanged (v.channel + 1, note, on, on ? velocity : 0); });
}

void Sq64Engine::end (Voice& v)
{
    if (v.note < 0)
        return;
    sounding.end (v.channel, v.note, [&] (bool on) { listener.noteChanged (v.channel + 1, v.note, on, 0); });
    v = {};
}

void Sq64Engine::endTied (int line, std::uint64_t except)
{
    for (auto& v : lines[(size_t) line].voices)
        if (v.note >= 0 && v.ties && ! v.byHand && ! NoteSet::has (except, v.note))
            end (v);
}

void Sq64Engine::endAll (bool handsToo)
{
    for (auto& l : lines)
    {
        for (auto& v : l.voices)
            if (handsToo || ! v.byHand)
                end (v);
        l.sliceAt = forever;
        l.slideNext = 0.0;
        if (handsToo)
            l.keysHeld = 0;
    }
    if (handsToo)
    {
        handKeys.fill ({});
        playControl (0, 0, 0);
    }
}

void Sq64Engine::allNotesOff()
{
    for (auto& k : handKeys)
        if (k.line >= 0)
            keyUp (k.line, k.note);
}

void Sq64Engine::midiNote (int channel, int note, int velocity)
{
    for (int i = 0; i < numLines; ++i)
    {
        const bool isDrum = i >= numMelody;
        const auto& g = project.globals;
        if (isDrum)
        {
            const auto& d = g.drums[(size_t) (i - numMelody)];
            if (d.receives != channel - 1 || note != (d.hears > 0 ? d.hears - 1 : d.note.get()))
                continue;
        }
        else if (g.melody[(size_t) i].receives != channel - 1)
            continue;
        velocity > 0 ? keyDown (i, note, velocity) : keyUp (i, note);
    }
}

void Sq64Engine::keyDown (int line, int note, int velocity)
{
    auto& l = lines[(size_t) line];
    const bool isDrum = line >= numMelody;
    const int own = isDrum ? project.globals.drums[(size_t) (line - numMelody)].note.get() : now (line).scaleOnRoot().snapped (note);
    const bool byStep = (int) project.stepLine == line, live = project.isRecording != 0 && isRunning();
    if (! isDrum && ! byStep && ! live && isRunning() && (KeysDo) project.globals.keysDo.get() == KeysDo::transpose)
    {
        project.transposed[(size_t) line] = (std::int8_t) std::clamp (note - keysFrom, -48, 60);
        return;
    }
    keyUp (line, note); // the same key twice without having been let go
    const auto key = std::find_if (handKeys.begin(), handKeys.end(), [] (const HandKey& k) { return k.line < 0; });
    if (key == handKeys.end())
        return;
    *key = { line, note, -1, beat };
    if (byStep)
    {
        // The first key of a chord takes the place of what was there.
        auto& step = now (line).steps[(size_t) std::min<int> (project.stepAt, maxSteps - 1)];
        step.notes = l.keysHeld == 0 ? NoteSet::only (own) : NoteSet::with (step.notes, own, mostNotes);
        step.change ([&] (Sound& s) { s.isOn = true; s.mod = std::min (velocity * 2, Sound::modUnits); });
    }
    else if (live)
        write (line, own, velocity, *key);
    if (std::none_of (l.voices.begin(), l.voices.end(), [] (const Voice& v) { return v.note >= 0; }))
        ++l.strikes;
    for (auto& v : l.voices) // by hand it may be the very note that the sequence plays
        if (v.note == own)
        {
            end (v);
            ++l.strikes;
        }
    start (line, own, velocity, forever, false, true);
    l.pitchTo = (float) own;
    l.slideBeats = 0.0;
    ++l.keysHeld;
}

void Sq64Engine::keyUp (int line, int note)
{
    for (auto& k : handKeys)
    {
        if (k.line != line || k.note != note)
            continue;
        auto& l = lines[(size_t) line];
        const int own = line >= numMelody ? project.globals.drums[(size_t) (line - numMelody)].note.get() : now (line).scaleOnRoot().snapped (note);
        for (auto& v : l.voices)
            if (v.byHand && v.note == own)
                end (v);
        writeEnd (k);
        k = {};
        l.keysHeld = std::max (0, l.keysHeld - 1);
        if ((int) project.stepLine == line && l.keysHeld == 0) // all let go: on to the next step, or it is done
        {
            const int next = project.stepAt + 1;
            if (next >= now (line).numSteps())
                project.stepLine = -1;
            else
                project.stepAt = (std::uint8_t) next;
        }
    }
}

// Writes a key into the step it is nearest to, as early or late as it was, or as RECORDINGS makes of that.
void Sq64Engine::write (int line, int note, int velocity, HandKey& key)
{
    auto& l = lines[(size_t) line];
    auto& p = now (line);
    if (l.step < 0)
        return;
    double part = (beat - l.startedAt) / l.stepBeats;
    if (const double to = recordTo[std::min<size_t> (project.globals.recordTo, recordTo.size() - 1)]; to > 0.0)
        part = std::round (part / to) * to;
    const bool isNext = part >= 0.5;
    const int at = isNext ? stepIn (line, l.count) : l.step;
    auto& step = p.steps[(size_t) at];
    const bool isOver = (KeysDo) project.globals.keysDo.get() == KeysDo::overwrite && l.keysHeld == 0;
    step.notes = ! step.isOn() || isOver || line >= numMelody ? NoteSet::only (note) : NoteSet::with (step.notes, note, mostNotes);
    step.change ([&] (Sound& s)
    {
        s.isOn = true;
        s.gate = 50;
        s.offset = std::clamp ((int) std::lround ((isNext ? part - 1.0 : part) * 100.0), -50, 49);
        s.mod = std::min (velocity * 2, Sound::modUnits);
    });
    if (isNext)
    {
        l.skip = l.count;
        l.at = std::max (beat + 2.0 * hair, timeOf (line, l.count));
    }
    key.step = at;
}

// Its length: a part of the step, or tied over as many as it was held.
void Sq64Engine::writeEnd (const HandKey& key)
{
    if (key.step < 0 || key.line < 0)
        return;
    auto& p = now (key.line);
    const int length = p.numSteps();
    double lasted = std::clamp ((beat - key.from) / p.stepBeats(), 0.02, (double) length);
    if (key.line >= numMelody || p.getOrder() != Order::plain)
        lasted = std::min (lasted, 1.0);
    const auto notes = p.steps[(size_t) key.step].notes.get();
    for (int i = 0; lasted > 0.0 && i < length; ++i, lasted -= 1.0)
    {
        auto& step = p.steps[(size_t) (((key.step + (p.isReversed != 0 ? -i : i)) % length + length) % length)];
        if (i > 0)
            step.notes = notes;
        step.change ([&] (Sound& s)
        {
            s.isOn = true;
            s.gate = lasted > 1.0 ? (int) gates::tie : std::clamp ((int) std::lround (lasted * 100.0), 1, (int) gates::longest);
        });
    }
}

// ---- Once a sample

void Sq64Engine::tick()
{
    const auto run = clock.run();
    if (run.begins)
    {
        if (project.shelf.hasNew (0))
        {
            projectAt = beat;
            takeProject (true);
        }
        run.fromStart ? toStart() : placeAll();
    }
    const float volts = bay.read (inSync);
    const bool moved = clock.advance (project.globals.syncInFalls != 0 ? 5.0f - volts : volts, settings.tempo);
    beat = clock.beat();
    if (run.isGoing)
    {
        if (moved)
        {
            endAll();
            placeAll();
        }
        if (projectAt >= 0.0 || project.shelf.hasNew (0))
            takeProject();
        for (int t = 0; t < numTracks; ++t)
            runChain (t);
        for (int i = 0; i < numLines; ++i)
        {
            takeWanted (i);
            play (i);
        }
    }
    else
    {
        if (run.ends)
        {
            endAll();
            placeAll();
        }
        for (int i = 0; i < numLines; ++i)
            takeWanted (i);
    }
    if (--controlIn <= 0)
    {
        controlIn = std::max (1, (int) (0.004 * sampleRate));
        sendControllers();
        tellPanel();
    }
    driveSockets();
}

void Sq64Engine::tellPanel() noexcept
{
    for (int i = 0; i < numLines; ++i)
    {
        const auto& l = lines[(size_t) i];
        project.patternOn[(size_t) i] = (std::int8_t) patternOf (i);
        project.stepOn[(size_t) i] = (std::int8_t) (isRunning() ? l.step : -1);
        project.isWaiting[(size_t) i] = l.wanted >= 0 ? 1 : 0;
    }
}

// A pad of CONTROL mode that sends a note: one of its own, beside whatever the tracks play.
void Sq64Engine::playControl (int channel, int note, int velocity)
{
    if (controlNote >= 0)
        sounding.end (controlOn, controlNote, [&] (bool on) { listener.noteChanged (controlOn + 1, controlNote, on, 0); });
    controlOn = channel;
    controlNote = velocity > 0 ? note : -1;
    if (velocity > 0)
        sounding.start (channel, note, [&] (bool on) { listener.noteChanged (channel + 1, note, on, on ? velocity : 0); });
}

void Sq64Engine::sendControllers()
{
    if (! isRunning())
        return;
    for (int i = 0; i < numLines; ++i)
    {
        auto& l = lines[(size_t) i];
        const auto& p = now (i);
        if (p.modGoes == byVelocity || l.step < 0 || settings.muted[(size_t) i])
            continue;
        const int number = std::min<int> (p.modGoes - 1, 127), value = std::clamp ((int) (modNow (l, p) * 0.5), 0, 127);
        if (std::exchange (l.sentTo, number) != number)
            l.sentValue = -1;
        if (std::exchange (l.sentValue, value) != value)
            listener.controllerChanged (channelOf (i) + 1, number, value);
    }
}

void Sq64Engine::driveSockets()
{
    const auto& g = project.globals;
    const auto isSounding = [] (const Line& l) { return std::any_of (l.voices.begin(), l.voices.end(), [] (const Voice& v) { return v.note >= 0; }); };
    for (int t = 0; t < numMelody; ++t)
    {
        auto& l = lines[(size_t) t];
        const auto& set = g.melody[(size_t) t];
        const auto& p = now (t);
        const double part = l.slideBeats > 0.0 ? std::clamp ((beat - l.slideFrom) / l.slideBeats, 0.0, 1.0) : 1.0;
        l.pitch = part >= 1.0 ? l.pitchTo : l.pitchFrom + (l.pitchTo - l.pitchFrom) * (float) curved ((Shape) std::min<int> (p.slide, 2), part);
        const float octaves = (l.pitch - (float) set.zeroNote) / 12.0f;
        float volts = octaves;
        switch ((PitchMode) set.pitchMode.get())
        {
            case PitchMode::hertzPerVolt: volts = std::exp2 (octaves); break; // twice as many volts for twice the pitch, 1 V at the reference note
            case PitchMode::v026:         volts = octaves * 0.26f; break;
            case PitchMode::v032:         volts = octaves * 0.32f; break;
            case PitchMode::v12:          volts = octaves * 1.2f; break;
            default: break;
        }
        bay.write (outMelody + 3 * t, std::clamp ((float) modNow (l, p) / (float) Sound::modUnits * (float) set.modVolts * 0.1f + (float) set.modBias * 0.01f, -1.0f, 11.0f));
        bay.write (outMelody + 3 * t + 1, std::clamp (volts + (float) set.pitchBias * 0.01f, -10.0f, 10.0f));
        bay.write (outMelody + 3 * t + 2, l.gate.process (isSounding (l), l.strikes, sampleRate) != (set.gateFalls != 0) ? (set.gateIsTen != 0 ? 10.0f : 5.0f) : 0.0f);
    }
    for (int d = 0; d < 8; ++d)
    {
        auto& l = lines[(size_t) (numMelody + d)];
        bay.write (outTrig + d, l.gate.process (isSounding (l), l.strikes, sampleRate) != (g.drums[(size_t) d].gateFalls != 0) ? (g.drumGateIsTen != 0 ? 10.0f : 5.0f) : 0.0f);
    }
    bay.write (outSync, clock.isInFirstPart (syncRates[std::min<size_t> (g.syncOut, syncRates.size() - 1)]) != (g.syncOutFalls != 0) ? 5.0f : 0.0f);
}
} // namespace omega::sq64
