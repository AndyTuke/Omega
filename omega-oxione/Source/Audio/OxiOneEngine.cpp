#include "Audio/OxiOneEngine.h"
#include "Sequencer/OxiOneArps.h"
#include "Sequencer/OxiOneChords.h"
#include "Sequencer/OxiOneDrums.h"
#include "Sequencer/OxiOneStages.h"

#include <cmath>
#include <string>

namespace omega::oxione
{
namespace
{
constexpr double hair = 1.0e-7; // beats: two times closer than this are the same
constexpr float gateVolts = 5.0f;
constexpr int voltsZeroNote = 36;
float voltsOf (int note) noexcept { return (float) (note - voltsZeroNote) / 12.0f; }
} // namespace

PatchBay OxiOneEngine::makePatchBay()
{
    std::vector<JackDef> outputs;
    for (int i = 1; i <= numCvs; ++i)
        outputs.push_back ({ "cv" + std::to_string (i), "CV " + std::to_string (i), JackKind::cv });
    for (int i = 1; i <= numGates; ++i)
        outputs.push_back ({ "gate" + std::to_string (i), "GATE " + std::to_string (i), JackKind::gate });
    outputs.push_back ({ "clockOut", "CLOCK OUT", JackKind::clock });
    return { std::move (outputs), { { "cvIn1", "CV IN 1", JackKind::cv }, { "cvIn2", "CV IN 2", JackKind::cv }, { "clockIn", "CLOCK IN", JackKind::clock } } };
}

OxiOneEngine::OxiOneEngine (Project& p, Listener& l) : project (p), listener (l), bay (makePatchBay()) { prepare (96000.0); }

void OxiOneEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    clock.prepare (sampleRate);
    for (auto& p : players)
        p = {};
    sounding.reset();
    handKeys.fill ({});
    cvSockets = {};
    gateSockets = {};
    stepKeysDown = 0;
    sent = {};
    handFor = {};
    controlIn = sendIn = 0;
    beat = 0.0;
}

void OxiOneEngine::beginBlock (const Settings& s)
{
    settings = s;
    clock.setSource (s.source, clockRates[std::min<size_t> (project.clockIn, clockRates.size() - 1)].pulses, s.hasHost);
    takePatterns (true);
    for (int i = 0; i < numSequencers; ++i)
        if (auto& p = players[(size_t) i]; p.hand.notes != 0 && p.keys == 0 && project.latch == 0)
            p.hand = {}; // LATCH let go

    Action a;
    while (project.actions.pop (a))
        switch (a.what)
        {
            case Action::noteOn:  keyDown (a.sequencer & 7, a.row & 7, a.note & 127, std::max<int> (1, a.velocity)); break;
            case Action::noteOff: keyUp (a.sequencer & 7, a.row & 7, a.note & 127); break;
            case Action::playSlot: askSlot (a.sequencer & 7, a.note); break;
            case Action::allOff:  allNotesOff(); endAll(); break;
            default: break;
        }
}

void OxiOneEngine::setRunning (bool on, bool transport)
{
    if (clock.source().setRunning (on, transport))
        toStart();
}

void OxiOneEngine::toStart()
{
    endAll();
    clock.toStart();
    beat = 0.0;
    for (auto& p : players)
        p.origin = 0.0;
    for (auto& l : songLanes)
        l = {};
    placeAll();
}

// ---- Time

// How long a line's steps are, and the one it comes to after count others: a loop, or its own way with what PERFORM turns.
double OxiOneEngine::beatsOf (const Pattern& p, int sequencer, int row) const noexcept
{
    const auto& loop = project.loops[(size_t) sequencer][(size_t) row];
    return loop.isOn != 0 && loop.rate != 0 && p.canLoop() ? divisions[std::min<size_t> (loop.rate - 1u, numDivisions - 1)].beats : p.tracks[(size_t) row].beats();
}

int OxiOneEngine::stepIn (const Pattern& p, int sequencer, int row, std::int64_t count) const noexcept
{
    const auto& track = p.tracks[(size_t) row];
    if (const auto& loop = project.loops[(size_t) sequencer][(size_t) row]; loop.isOn != 0 && p.canLoop())
        return std::min<int> (maxSteps - 1, loop.first + (int) (count % std::max<int> (1, loop.length)));
    const int length = track.length(), at = stepAt ((Direction) track.direction.get(), count, length, sequencer * numRows + row);
    return track.first() + ((at - project.turned[(size_t) sequencer]) % length + length) % length;
}

// When a line plays the step it comes to after count steps.
double OxiOneEngine::timeOf (const Pattern& p, int row, std::int64_t count, double origin, int sequencer) const noexcept
{
    const auto& t = p.tracks[(size_t) row];
    const double length = beatsOf (p, sequencer, row);
    if (p.getMode() == Mode::player)
        return p.clip == nullptr || p.clip->notes.empty() ? forever : origin + p.clip->timeOf (count) + nudgeOf (sequencer);
    const bool isSaga = p.getMode() == Mode::saga;
    int stage = 0;
    std::int64_t place = count; // in steps
    if (isSaga)
    {
        const Stages stages (p, sequencer * numRows);
        stage = stages.stage (count);
        place = stages.start (count);
    }
    const int at = isSaga ? stage : stepIn (p, sequencer, row, count);
    const int own = t.swing;
    double late = (double) p.steps[(size_t) row][(size_t) at].getSound().offset * 0.01;
    if (place & 1)
        late += (double) (std::clamp<int> (own != 0 ? own : p.swing.get(), 10, 90) - 50) * 0.02;
    if (const int g = project.groove; g > 0 && g <= (int) grooves.size())
        late += grooves[(size_t) (g - 1)].late[(size_t) (place % std::clamp<int> (project.grooveLength, 1, 16))] * project.grooveTime * 0.0001;
    const double time = origin + ((double) place + std::clamp (late, -0.95, 0.95)) * length + nudgeOf (sequencer);
    return count == 0 ? std::max (origin, time) : time; // the first has nowhere earlier to go
}

// Puts every line at the first step that is still to come.
void OxiOneEngine::place (int sequencer) noexcept
{
    auto& player = players[(size_t) sequencer];
    if (beat < player.origin - 0.5)
        player.origin = 0.0; // the song has gone back to before the pattern was launched
    const auto& pattern = now (sequencer);
    for (int row = 0; row < numRows; ++row)
    {
        auto& line = player.lines[(size_t) row];
        line = {};
        if (row >= pattern.rows())
            continue;
        line.stepBeats = beatsOf (pattern, sequencer, row);
        const double passed = beat - player.origin;
        line.count = std::max<std::int64_t> (0, (std::int64_t) std::floor (passed / line.stepBeats) - 2);
        if (pattern.getMode() == Mode::saga)
        {
            const Stages stages (pattern, sequencer * numRows);
            line.round = stages.total();
            line.count = stages.countAt (line.count);
        }
        else if (pattern.getMode() == Mode::player)
            line.count = pattern.clip == nullptr ? 0 : std::max<std::int64_t> (0, (std::int64_t) std::floor (passed / roundBeats (pattern, sequencer)) - 1) * (std::int64_t) pattern.clip->notes.size();
        while ((line.at = timeOf (pattern, row, line.count, player.origin, sequencer)) < beat - hair)
            ++line.count;
        line.lastAt = beat - 1.0;
        // The step it is in the middle of, for the panel, though it is not heard until the next.
        if (line.count > 0)
        {
            const int voiceLuck = sequencer * numRows + row;
            if (pattern.getMode() == Mode::matriceal)
            {
                line.walk.goTo (line.count - 1, pattern, row, voiceLuck);
                line.step = line.walk.places[Lane::trigger];
            }
            else if (pattern.getMode() == Mode::saga)
                line.step = Stages (pattern, voiceLuck).stage (line.count - 1);
            else if (pattern.getMode() == Mode::player)
                line.step = pattern.clip == nullptr || pattern.clip->notes.empty() ? -1 : pattern.clip->notes[(size_t) ((line.count - 1) % (std::int64_t) pattern.clip->notes.size())].at / 6;
            else
                line.step = stepIn (pattern, sequencer, row, line.count - 1);
        }
    }
    if (pattern.getMode() == Mode::domino)
        player.lines[0].fallen = fallenBefore (sequencer, player.lines[0].count);
    // The chord it had last, for those that follow it.
    player.heard = 0;
    if (const auto& line = player.lines[0]; line.count > 0 && (pattern.getMode() == Mode::poly || pattern.getMode() == Mode::chord))
        for (int back = 0; back < pattern.tracks[0].length() && player.heard == 0; ++back)
        {
            const auto& step = pattern.steps[0][(size_t) stepIn (pattern, sequencer, 0, std::max<std::int64_t> (0, line.count - 1 - back))];
            if (step.isOn() && ! step.getSound().muted)
                player.heard = pattern.getMode() == Mode::chord ? notesOf (step.getChord(), Notes::at (Notes::checked (step.notes), 0), pattern.scaleOnRoot(), false) : Notes::checked (step.notes);
        }
    player.grid = {};
    if (player.hand.notes != 0)
        placeArp (sequencer, true, beat);
    findNext (sequencer);
}

void OxiOneEngine::findNext (int sequencer) noexcept
{
    auto& player = players[(size_t) sequencer];
    player.next = std::min (player.grid.at, player.hand.at);
    for (const auto& l : player.lines)
        player.next = std::min ({ player.next, l.at, l.repeatAt, l.strum.at });
    for (const auto& v : player.voices)
        if (v.note >= 0 && ! v.byHand)
            player.next = std::min (player.next, v.until);
}

// Once through a pattern.
double OxiOneEngine::roundBeats (const Pattern& p, int sequencer) const noexcept
{
    const auto& t = p.tracks[0];
    if (p.getMode() == Mode::player)
        return p.clip == nullptr ? 4.0 : p.clip->bars * 4.0;
    return t.beats() * (p.getMode() == Mode::saga ? Stages (p, sequencer * numRows).total() : t.length());
}

double OxiOneEngine::launchMoment (int sequencer) const noexcept
{
    const int at = std::min<int> (project.launch, launchAt::count - 1);
    const auto& player = players[(size_t) sequencer];
    if (at == launchAt::atOnce || ! clock.source().isRunning())
        return beat;
    double every = launchAt::beats[at], from = 0.0;
    if (at == launchAt::patternEnd)
    {
        every = roundBeats (now (sequencer), sequencer);
        from = player.origin;
    }
    return from + std::ceil ((beat - from) / every - 1.0e-6) * every;
}

void OxiOneEngine::takePatterns (bool onlyUrgent)
{
    for (int s = 0; s < numSequencers; ++s)
    {
        auto& player = players[(size_t) s];
        if (! project.playing.hasNew ((size_t) s))
        {
            player.launchTime = -1.0;
            continue;
        }
        if (songLanes[(size_t) s].pattern != nullptr) // the song plays; its own is only changed behind it
        {
            project.playing.take ((size_t) s);
            continue;
        }
        const bool urgent = project.playing.newIsUrgent ((size_t) s);
        if (! urgent)
        {
            if (player.launchTime < 0.0 || player.launchTime > launchMoment (s) + hair)
                player.launchTime = launchMoment (s);
            if (beat < player.launchTime - hair && clock.source().isRunning())
                continue;
        }
        else if (! onlyUrgent)
            continue;
        const double from = player.launchTime;
        if (! project.playing.take ((size_t) s))
            continue;
        for (auto& v : player.voices)
            if (v.note >= 0 && ! v.byHand)
                end (v);
        if (! urgent)
            player.origin = clock.source().isRunning() ? from : 0.0;
        player.launchTime = -1.0;
        place (s);
    }
}

// ---- The song

// Puts a sequencer into the slot of the song that plays at this moment: from the song's beginning, or from the slot chosen by
// hand last, one after another.
void OxiOneEngine::placeSong (int s) noexcept
{
    auto& plan = project.plan.playing (0);
    auto& lane = songLanes[(size_t) s];
    const int leader = plan.song.master > 0 && plan.song.master <= numSequencers ? plan.song.master - 1 : s;
    const auto& from = plan.song.lanes[(size_t) leader];
    const int first = Song::firstOf (from);
    if (! plan.isOn || first < 0 || ! clock.source().isRunning())
    {
        if (lane.pattern != nullptr)
            players[(size_t) s].origin = 0.0;
        lane = {};
        project.columnOn[(size_t) s] = project.columnNext[(size_t) s] = -1;
        return;
    }
    if (lane.startColumn < 0 || beat < lane.startFrom - hair || ! from[(size_t) lane.startColumn].isThere())
    {
        lane.startColumn = first;
        lane.startFrom = 0.0;
        lane.startCount = 0;
    }
    int column = lane.startColumn;
    lane.from = lane.startFrom;
    lane.count = lane.startCount;
    for (int guard = 0; guard < 20000; ++guard)
    {
        const auto& slot = from[(size_t) column];
        lane.until = slot.repeats == 0 ? forever : lane.from + slot.repeats * (slot.pattern == SongSlot::blank ? 4.0 : roundBeats (plan.of (leader, column), leader));
        lane.coming = slot.repeats == 0 ? -1 : Song::after (from, column, lane.count, 300 + leader);
        if (lane.coming < 0 || beat < lane.until - hair)
            break;
        column = lane.coming;
        lane.from = lane.until;
        ++lane.count;
    }
    lane.column = column;
    lane.pattern = &plan.of (s, column);
    players[(size_t) s].origin = lane.from;
    project.columnOn[(size_t) s] = (std::int8_t) column;
    project.columnNext[(size_t) s] = -1;
}

// A slot chosen by hand comes when a loaded pattern would.
void OxiOneEngine::askSlot (int s, int column)
{
    const auto& plan = project.plan.playing (0);
    if (column >= songColumns || ! plan.isOn)
        return;
    const int leader = plan.song.master > 0 && plan.song.master <= numSequencers ? plan.song.master - 1 : s;
    if (! plan.song.lanes[(size_t) leader][(size_t) column].isThere())
        return;
    const double moment = launchMoment (leader);
    for (int i = 0; i < numSequencers; ++i)
        if (i == s || leader != s || plan.song.master > 0)
        {
            songLanes[(size_t) i].asked = column;
            songLanes[(size_t) i].askedFor = moment;
        }
}

void OxiOneEngine::sendProgram (int s, int column)
{
    const auto& slot = project.plan.playing (0).song.lanes[(size_t) s][(size_t) column];
    if (slot.program > 0 || slot.bank > 0)
        listener.programChanged (now (s).tracks[0].channel + 1, slot.bank - 1, slot.program - 1);
}

// Every sample: a change of the song itself, and each sequencer on to its next slot.
void OxiOneEngine::runSong()
{
    const bool isFresh = project.plan.hasNew (0) && project.plan.take (0);
    if (isFresh)
        for (int s = 0; s < numSequencers; ++s)
        {
            auto& lane = songLanes[(size_t) s];
            const bool was = lane.pattern != nullptr;
            const auto column = lane.column;
            const double from = lane.from;
            placeSong (s);
            if (! was && lane.pattern == nullptr)
                continue;
            if (was != (lane.pattern != nullptr) || column != lane.column || std::abs (from - lane.from) > hair)
                endTied (s, 0, 0);
            place (s);
        }
    if (! project.plan.playing (0).isOn)
        return;
    for (int s = 0; s < numSequencers; ++s)
    {
        auto& lane = songLanes[(size_t) s];
        if (lane.pattern == nullptr)
            continue;
        const bool isAsked = lane.asked >= 0;
        const double end = isAsked ? std::min (lane.askedFor, lane.until) : lane.until;
        const int coming = isAsked ? lane.asked : lane.coming;
        const double ahead = isAsked ? 0.5 : (lane.until - lane.from) / std::max (1, project.plan.playing (0).song.lanes[(size_t) s][(size_t) lane.column].repeats);
        project.columnNext[(size_t) s] = (std::int8_t) (isAsked || beat >= end - ahead ? coming : -1);
        const int needed = coming >= 0 && beat >= end - 2.0 / 24.0 - hair ? coming : lane.column; // a little ahead, so that the other device is ready
        if (std::exchange (lane.told, needed) != needed)
            sendProgram (s, needed);
        if (beat < end - hair)
            continue;
        for (auto& v : players[(size_t) s].voices)
            if (v.note >= 0 && ! v.byHand && (v.ties || v.until > end + hair))
                this->end (v);
        lane.startCount = lane.count + 1;
        lane.startColumn = coming;
        lane.startFrom = end;
        lane.asked = -1;
        placeSong (s);
        place (s);
    }
}

// ---- Steps

void OxiOneEngine::play (int sequencer)
{
    auto& player = players[(size_t) sequencer];
    const auto& pattern = now (sequencer);
    player.moved = movedNow (sequencer);
    if (pattern.getMode() == Mode::saga && player.lines[0].round != Stages (pattern, sequencer * numRows).total())
        place (sequencer); // a stage has become longer or shorter, and all that come after it have moved

    // Everything due by now, the earliest first; at the same moment ends come before repeats, and those before new steps.
    for (int guard = 0; guard < 256; ++guard)
    {
        double when = beat + hair;
        int row = -1;
        Voice* ending = nullptr;
        bool isRepeat = false, isStrum = false;
        const ArpPlayer* arp = nullptr;
        for (auto& v : player.voices)
            if (v.note >= 0 && ! v.byHand && v.until <= when)
            {
                when = v.until - hair;
                ending = &v;
            }
        for (const auto* a : { &player.hand, &player.grid })
            if (a->at <= when)
            {
                when = a->at - hair;
                arp = a;
                ending = nullptr;
            }
        for (int r = 0; r < numRows; ++r)
        {
            const auto& l = player.lines[(size_t) r];
            if (l.strum.at <= when) { when = l.strum.at - hair; row = r; isRepeat = false; isStrum = true;  ending = nullptr; arp = nullptr; }
            if (l.repeatAt <= when) { when = l.repeatAt - hair; row = r; isRepeat = true;  isStrum = false; ending = nullptr; arp = nullptr; }
            if (l.at <= when)       { when = l.at - hair;       row = r; isRepeat = false; isStrum = false; ending = nullptr; arp = nullptr; }
        }
        if (ending != nullptr)
            end (*ending);
        else if (arp != nullptr)
            playArp (sequencer, arp == &player.hand);
        else if (row < 0)
            break;
        else if (isStrum)
        {
            auto& s = player.lines[(size_t) row].strum;
            const int note = Notes::at (s.notes, s.index++);
            const double at = s.at;
            s.at = s.index < Notes::count (s.notes) ? at + s.every : forever;
            if (at < s.until)
                sound (sequencer, row, note, s.velocity, s.until, s.ties, false, true, s.glide);
        }
        else if (isRepeat)
        {
            auto& l = player.lines[(size_t) row];
            const double at = l.repeatAt;
            l.repeatAt = --l.repeatsLeft > 0 ? at + l.repeatEvery : forever;
            ++l.repeatIndex;
            if (when::passes (l.sound.repeatChance, { l.count, luck (l.count * 16 + l.repeatIndex, sequencer * numRows + row, 5), l.lastPassed, project.flowHeld != 0 }))
                strike (sequencer, row, at, l.stepBeats);
        }
        else
            beginStep (sequencer, row);
    }
    // A change of its division moves a line to its new place in the song.
    for (int r = 0; r < pattern.rows(); ++r)
        if (player.lines[(size_t) r].stepBeats != beatsOf (pattern, sequencer, r))
        {
            place (sequencer);
            break;
        }
    findNext (sequencer);
}

// What the lanes, LFOs and inputs and the pattern's wandering make of a step that is about to play. False: it rests this time.
bool OxiOneEngine::wanders (const Pattern& pattern, const Moved& moved, int row, std::int64_t count, int voiceLuck, Sound& sound) noexcept
{
    if (rests (pattern, moved, row, count, voiceLuck))
        return false;
    colour (pattern, moved, row, count, voiceLuck, sound);
    return true;
}

bool OxiOneEngine::rests (const Pattern& pattern, const Moved& moved, int row, std::int64_t count, int voiceLuck) noexcept
{
    const auto chance = [&] (int percent, std::uint32_t what) { return percent > 0 && luck (count, voiceLuck, what) * 100.0f < (float) percent; };
    if (chance (-moved.of (ModTo::chance), 50))
        return true;
    const auto& w = pattern.wander;
    if ((w.spared >> row) & 1)
        return false;
    const int again = moved.on (ModTo::wRetrigger, w.retrigger, -100, 100);
    return chance (moved.on (ModTo::wTrig, w.trig, 0, 100), 51) || chance (again < 0 ? -again : again / 3, 52);
}

void OxiOneEngine::colour (const Pattern& pattern, const Moved& moved, int row, std::int64_t count, int voiceLuck, Sound& sound) noexcept
{
    // First what the lanes, LFOs and inputs make of it, which is the same each time.
    sound.velocity = moved.on (ModTo::velocity, sound.velocity, 1, 127);
    if (sound.gate <= gate::longest)
        sound.gate = moved.on (ModTo::gate, sound.gate, gate::shortest, gate::longest);
    sound.repeats = moved.on (ModTo::repeats, sound.repeats, 1, 15);
    sound.glide = moved.on (ModTo::glide, sound.glide, 0, 100);

    const auto& w = pattern.wander;
    if ((w.spared >> row) & 1)
        return;
    const auto as = [&moved] (ModTo to, int own, int low = 0) { return moved.on (to, own, low, 100); };
    const int again = as (ModTo::wRetrigger, w.retrigger, -100), velocity = as (ModTo::wVelocity, w.velocity), length = as (ModTo::wGate, w.gate), repeats = as (ModTo::wRepeats, w.repeats);
    const auto chance = [&] (int percent, std::uint32_t what) { return percent > 0 && luck (count, voiceLuck, what) * 100.0f < (float) percent; };
    const auto either = [&] (std::uint32_t what) { return luck (count, voiceLuck, what) * 2.0f - 1.0f; };
    sound.velocity = std::clamp (sound.velocity + (int) std::lround (either (53) * 0.64f * (float) velocity), 1, 127);
    if (sound.gate <= gate::longest)
        sound.gate = std::clamp ((int) std::lround ((float) sound.gate * std::exp2 (either (54) * 0.02f * (float) length)), (int) gate::shortest, (int) gate::longest);
    if (chance (repeats, 55) || chance (again, 56))
        sound.repeats = 2 + std::min (2, (int) (luck (count, voiceLuck, 57) * 3.0f));
}

// Whether a step that has notes plays this time round, and what becomes of its sound if it does.
bool OxiOneEngine::triggers (const Pattern& pattern, const Moved& moved, int row, std::int64_t count, int voiceLuck, Sound& sound, bool& lastPassed) const noexcept
{
    if (sound.muted)
        return false;
    const auto& track = pattern.tracks[(size_t) row];
    const auto round = count / roundOf ((Direction) track.direction.get(), track.length());
    const bool passes = when::passes (sound.trig, { round, luck (count, voiceLuck, 3), lastPassed, project.flowHeld != 0 });
    if (sound.trig > when::always && sound.trig != when::before && sound.trig != when::notBefore)
        lastPassed = passes;
    return passes && wanders (pattern, moved, row, count, voiceLuck, sound);
}

// How often a step's pitch has moved: worked out from the times round, so that it is the same wherever the song is started.
void OxiOneEngine::setClimb (Line& l, const Climb& climb, std::int64_t round, int step, int voiceLuck, int repeats) const noexcept
{
    l.climb = climb;
    l.climbed = 0;
    if (climb.amount == 0)
        return;
    const auto each = climb.what == Climb::steps ? 1 : climb.what == Climb::repeats ? repeats - 1 : repeats;
    std::int64_t rounds = round;
    if (climb.chance != when::always)
    {
        rounds = 0;
        for (auto r = std::max<std::int64_t> (0, round - 512); r < round; ++r)
            rounds += when::passes (climb.chance, { r, luck (r * maxSteps + step, voiceLuck, 4), false, false }) ? 1 : 0;
        if (! when::passes (climb.chance, { round, luck (round * maxSteps + step, voiceLuck, 4), l.lastPassed, project.flowHeld != 0 }))
        {
            if (climb.skips)
                rounds = std::max<std::int64_t> (0, rounds - 1);
            else
                l.climb.amount = 0;
        }
    }
    l.climbed = rounds * each;
}

// How often a DOMINO's triggers and their repeats have moved its notes on by the time it comes to a step: all of them played
// through from the pattern's beginning, so that the same place in the song always has the same note.
std::int64_t OxiOneEngine::fallenBefore (int sequencer, std::int64_t count) const noexcept
{
    const auto& pattern = now (sequencer);
    const auto& moved = players[(size_t) sequencer].moved;
    const auto& track = pattern.tracks[0];
    const int voiceLuck = sequencer * numRows;
    const double beats = track.beats();
    std::int64_t fallen = 0;
    bool lastPassed = false;
    struct { int left = 0, index = 0, chance = when::always; double at = forever, every = 0.0; } again;
    for (auto n = std::max<std::int64_t> (0, count - 65536); n <= count; ++n) // at 1/16, four thousand bars
    {
        const double now = timeOf (pattern, 0, n, 0.0, sequencer);
        for (; again.left > 0 && again.at <= now + hair; --again.left, again.at += again.every)
        {
            ++again.index;
            fallen += when::passes (again.chance, { n, luck (n * 16 + again.index, voiceLuck, 5), lastPassed, false }) ? 1 : 0;
        }
        const auto& step = pattern.steps[0][(size_t) stepIn (pattern, sequencer, 0, n)];
        auto sound = step.getSound();
        if (n == count || ! step.isOn() || ! triggers (pattern, moved, 0, n, voiceLuck, sound, lastPassed))
            continue;
        ++fallen;
        again = { sound.repeats - 1, 0, sound.repeatChance, 0.0, beats * sound.duration / sound.repeats };
        again.at = now + again.every;
    }
    return fallen;
}

// A DOMINO's trigger moves its notes on by one, and what is there is what the trigger sounds. False: a rest.
bool OxiOneEngine::fall (int sequencer)
{
    auto& player = players[(size_t) sequencer];
    auto& l = player.lines[0];
    const auto& pattern = now (sequencer);
    const auto& track = pattern.tracks[1];
    const auto direction = (Direction) track.direction.get();
    const int voiceLuck = sequencer * numRows + 1, first = std::min (track.first(), 31), length = std::min (track.length(), 32 - first);
    const auto count = l.fallen++, round = count / roundOf (direction, length);
    const int at = first + stepAt (direction, count, length, voiceLuck);
    player.lines[1].step = at;

    const auto& step = pattern.steps[1][(size_t) at];
    auto own = step.getSound();
    l.notes = Notes::checked (step.notes);
    if (l.notes == 0 || own.muted || ! when::passes (own.trig, { round, luck (count, voiceLuck, 3), l.lastPassed, project.flowHeld != 0 }))
        return false;
    colour (pattern, player.moved, 0, count, voiceLuck, own);
    l.sound.velocity = own.velocity;
    l.sound.gate = own.gate;
    l.sound.glide = own.glide;
    l.sound.range = own.range;
    const int ramp = l.climb.ramp; // of the trigger's repeats
    auto climb = step.getClimb();
    climb.what = Climb::steps;
    climb.ramp = ramp;
    setClimb (l, climb, round, at, voiceLuck, 1);
    return true;
}

// The note of a MIDI file that a PLYR has come to.
void OxiOneEngine::playClip (int sequencer, std::int64_t count, double at)
{
    auto& player = players[(size_t) sequencer];
    const auto& pattern = now (sequencer);
    if (pattern.clip == nullptr || pattern.clip->notes.empty())
    {
        player.lines[0].at = forever;
        return;
    }
    const auto& note = pattern.clip->notes[(size_t) (count % (std::int64_t) pattern.clip->notes.size())];
    player.lines[0].step = note.at / 6;
    Sound own;
    own.velocity = note.velocity;
    if (settings.muted[(size_t) sequencer] || pattern.tracks[0].muted != 0 || ! wanders (pattern, player.moved, 0, count, sequencer * numRows, own))
        return;
    const int by = settings.transpose[(size_t) sequencer] + player.moved.of (ModTo::pitch) + 12 * player.moved.of (ModTo::octave);
    sound (sequencer, 0, std::clamp (note.note + by, 0, 127), own.velocity, at + (double) note.length / Clip::ticksPerBeat, false, false, false, 0.0);
}

void OxiOneEngine::beginStep (int sequencer, int row)
{
    auto& player = players[(size_t) sequencer];
    auto& l = player.lines[(size_t) row];
    auto& pattern = now (sequencer);
    const auto& track = pattern.tracks[(size_t) row];
    const auto mode = pattern.getMode();
    if (row >= pattern.rows()) // of a mode with more lines, which it has just left
    {
        l = {};
        return;
    }
    const auto direction = (Direction) track.direction.get();
    const int length = track.length(), voiceLuck = sequencer * numRows + row;
    const auto count = l.count;
    const double at = l.at;
    l.step = mode == Mode::saga ? Stages (pattern, voiceLuck).stage (count) : stepIn (pattern, sequencer, row, count);
    ++l.count;
    l.lastAt = at;
    l.at = std::max (at + hair, timeOf (pattern, row, l.count, player.origin, sequencer));
    if (mode == Mode::player)
        return playClip (sequencer, count, at);
    if (mode == Mode::matriceal)
    {
        if (beginMatrixStep (sequencer, row, count))
            strike (sequencer, row, at, l.stepBeats);
        return;
    }

    auto& step = pattern.steps[(size_t) row][(size_t) l.step];
    if (mode == Mode::stochastic)
        inventStep (pattern, player.moved, step, count, voiceLuck);
    auto notes = Notes::checked (step.notes);
    auto sound = step.getSound();
    if (mode == Mode::multitrack && row < numDrumLines && notes == 0)
        if (const auto hit = drums::at (pattern.drums, row, l.step, count, voiceLuck, player.moved.of (ModTo::drums) + project.fill[(size_t) sequencer] * 25); hit.on)
        {
            notes = Notes::only (track.note);
            sound = {};
            sound.velocity = hit.velocity;
        }
    const bool byHand = l.skip == count;
    if (byHand)
        l.skip = -1;
    if (notes == 0 || ! triggers (pattern, player.moved, row, count, voiceLuck, sound, l.lastPassed) || byHand)
    {
        if (! byHand)
            endTied (sequencer, row, 0);
        return;
    }

    l.sound = sound;
    l.chord = step.getChord();
    l.notes = notes;
    l.repeatIndex = 0;
    l.repeats = sound.repeats;
    l.repeatsLeft = sound.repeats - 1;
    l.repeatEvery = l.stepBeats * sound.duration / sound.repeats;
    l.repeatAt = l.repeatsLeft > 0 ? at + l.repeatEvery : forever;
    setClimb (l, step.getClimb(), count / roundOf (direction, length), l.step, voiceLuck, sound.repeats);
    strike (sequencer, row, at, l.stepBeats * (mode == Mode::saga ? sound.duration : 1));
}

// The notes of a line's step, or of one of its repeats.
void OxiOneEngine::strike (int sequencer, int row, double at, double stepBeats)
{
    auto& player = players[(size_t) sequencer];
    auto& l = player.lines[(size_t) row];
    const auto& pattern = now (sequencer);
    const auto mode = pattern.getMode();
    l.strum.at = forever;
    if (row >= pattern.rows())
        return;
    const auto& track = pattern.tracks[(size_t) row];
    if (mode == Mode::domino && ! fall (sequencer))
        return endTied (sequencer, row, 0);
    if (settings.muted[(size_t) sequencer] || track.muted != 0)
    {
        player.heard = 0;
        endTied (sequencer, row, 0);
        return;
    }

    const auto scale = pattern.scaleOnRoot();
    const auto climbs = l.climbed + (l.climb.what == Climb::steps ? 0 : l.repeatIndex);
    const bool movesNow = l.climb.what != Climb::repeats || l.repeatIndex > 0;
    int by = movesNow ? l.climb.after (climbs) : 0;
    if (l.sound.range > 0)
        by += (int) std::floor (luck (l.count * 16 + l.repeatIndex, sequencer * numRows + row, 6) * (float) (2 * l.sound.range + 1)) - l.sound.range;
    int transpose = settings.transpose[(size_t) sequencer];
    int octaves = 0;
    if (const auto& w = pattern.wander; ((w.spared >> row) & 1) == 0)
    {
        const auto chance = [&] (int percent, std::uint32_t what) { return luck (l.count - 1, sequencer * numRows + row, what) * 100.0f < (float) percent; };
        if (chance (player.moved.on (ModTo::wOctave, w.octave, 0, 100), 41))
            octaves = luck (l.count - 1, sequencer * numRows + row, 42) < 0.5f ? -12 : 12;
        if (chance (player.moved.on (ModTo::wNote, w.note, 0, 100), 43))
            by += (int) std::floor (luck (l.count - 1, sequencer * numRows + row, 44) * 9.0f) - 4;
    }
    octaves += 12 * player.moved.of (ModTo::octave);
    transpose += player.moved.of (ModTo::pitch);
    const auto chord = leadersChord (sequencer);
    const int chordSize = Notes::count (chord), home = pattern.rows() > 1 ? (int) track.note : (int) pattern.root;
    auto notes = Notes::each (l.notes, [&] (int n)
    {
        n = scale.moved (n, by) + octaves;
        if (chordSize > 0)
        {
            // Its degrees are the chord's notes, the lowest of them near its own root.
            const int degree = scale.degree (n) - scale.degree (home), turn = degree >= 0 ? degree / chordSize : -((chordSize - 1 - degree) / chordSize);
            const int lowest = Notes::at (chord, 0), octave = (int) std::floor ((float) (home - lowest) / 12.0f + 0.5f);
            return std::clamp (Notes::at (chord, degree - turn * chordSize) + 12 * (octave + turn), 0, 127);
        }
        return std::clamp (transpose != 0 ? scale.snapped (n + transpose) : n, 0, 127);
    });

    int strum = 0;
    if (mode == Mode::chord)
    {
        auto kind = l.chord;
        kind.type = player.moved.on (ModTo::chordType, kind.type, 0, Chord::numTypes - 1);
        kind.voicing = player.moved.on (ModTo::voicing, kind.voicing, 0, Chord::numVoicings - 1);
        kind.spread = player.moved.on (ModTo::spread, kind.spread, 0, Chord::mostSpread);
        strum = player.moved.on (ModTo::strum, kind.strum, -100, 100);
        notes = notesOf (kind, Notes::at (notes, 0), scale, pattern.bass != 0);
        l.bass = pattern.bass != 0 ? Notes::at (notes, 0) : -1;
    }

    player.heard = notes;

    const float through = l.repeats > 1 ? (float) l.repeatIndex / (float) (l.repeats - 1) : 0.0f;
    const int velocity = std::clamp ((int) std::lround ((float) l.sound.velocity * (1.0f + (float) l.climb.ramp * 0.01f * through) * accentAt (sequencer, l.count - 1)), 1, 127);
    const double lasts = l.repeats > 1 ? l.repeatEvery : stepBeats;
    const bool isLast = l.repeatsLeft <= 0, ties = l.sound.gate >= gate::tie && isLast;
    const double until = ties ? forever : at + lasts * std::min (l.sound.gate, (int) gate::tie) * 0.01;
    const double glide = stepBeats * l.sound.glide * 0.01;

    if ((mode == Mode::poly || mode == Mode::chord) && pattern.gridArp.type != Arpeggio::off)
    {
        auto& a = player.grid;
        const bool goesOn = a.ties && a.notes == notes && l.repeatIndex == 0;
        a.notes = notes;
        a.velocity = velocity;
        a.until = until;
        a.ties = ties;
        endTied (sequencer, row, notes);
        if (! goesOn)
        {
            a.count = 0;
            placeArp (sequencer, false, at);
        }
        return;
    }

    // Legato: the new notes begin before the old ones end.
    std::uint64_t old = 0;
    for (const auto& v : player.voices)
        if (v.note >= 0 && v.ties)
            old = Notes::with (old, v.note, 8);
    const bool overlaps = l.sound.gate == gate::legato;
    if (! overlaps)
        endTied (sequencer, row, notes);
    const int count = Notes::count (notes);
    if (strum != 0 && count > 1)
    {
        if (strum < 0) // from the top
        {
            std::uint64_t turned = 0;
            for (int i = count - 1; i >= 0; --i)
                turned = Notes::with (turned, Notes::at (notes, i), 8);
            notes = turned;
        }
        const double every = lasts * std::abs (strum) * 0.01 / count;
        l.strum.notes = notes; l.strum.index = 1; l.strum.at = at + every; l.strum.every = every;
        l.strum.until = until; l.strum.glide = glide; l.strum.velocity = velocity; l.strum.ties = ties;
    }
    for (int i = 0; i < (strum != 0 ? std::min (count, 1) : count); ++i)
        sound (sequencer, row, Notes::at (notes, i), velocity, until, ties, overlaps, l.repeatIndex == 0, glide);
    if (overlaps)
        endTied (sequencer, row, notes);
}

// The chord that a sequencer's notes are taken from: closed up, from its root; 0 for none.
std::uint64_t OxiOneEngine::leadersChord (int sequencer) const noexcept
{
    const int leader = now (sequencer).leader - 1;
    if (leader < 0 || leader >= numSequencers || leader == sequencer)
        return 0;
    const auto& from = players[(size_t) leader];
    const auto& pattern = now (leader);
    if (pattern.getMode() != Mode::chord && pattern.getMode() != Mode::poly)
        return 0;
    std::uint64_t held = 0; // what is held on its keys comes first
    for (const auto& v : from.voices)
        if (v.note >= 0 && v.byHand)
            held = Notes::with (held, v.note, 8);
    const auto heard = held != 0 ? held : from.heard;
    std::array<int, 8> all {};
    const int count = Notes::count (heard);
    int lowest = 127;
    for (int i = 0; i < count; ++i)
        lowest = std::min (lowest, Notes::at (heard, i));
    for (int i = 0; i < count; ++i)
        all[(size_t) i] = lowest + (Notes::at (heard, i) - lowest) % 12;
    std::sort (all.begin(), all.begin() + count);
    std::uint64_t closed = 0;
    for (int i = 0; i < count; ++i)
        if (! Notes::has (closed, all[(size_t) i]))
            closed = Notes::with (closed, all[(size_t) i], 8);
    return closed;
}

// How much louder or softer the groove makes a step.
float OxiOneEngine::accentAt (int sequencer, std::int64_t count) const noexcept
{
    const int g = project.groove;
    if (g <= 0 || g > (int) grooves.size() || count < 0 || now (sequencer).getMode() == Mode::player)
        return 1.0f;
    return 1.0f + (float) grooves[(size_t) (g - 1)].accent[(size_t) (count % std::clamp<int> (project.grooveLength, 1, 16))] * (float) project.grooveAccent * 0.0001f;
}

// One note of a step, on the voice that suits it; the same one tied to the step before may ring on.
void OxiOneEngine::sound (int sequencer, int row, int note, int velocity, double until, bool ties, bool overlaps, bool mayRingOn, double glide)
{
    auto& player = players[(size_t) sequencer];
    const auto& pattern = now (sequencer);
    const auto mode = pattern.getMode();
    const int voice = voiceOf (player, pattern, row, note);
    auto& v = player.voices[(size_t) voice];
    if (mayRingOn && v.note == note && v.ties && ! v.byHand)
    {
        v.until = until;
        v.ties = ties;
        return;
    }
    int channel = pattern.tracks[(size_t) row].channel;
    if (mode == Mode::chord && pattern.bass != 0 && pattern.bassChannel > 0 && note == player.lines[(size_t) row].bass)
        channel = pattern.bassChannel - 1;
    const Voice was = v;
    if (overlaps && was.note >= 0 && was.note != note)
    {
        v.note = -1;
        start (sequencer, voice, note, channel, velocity, until, ties, glide);
        Voice ended = was;
        end (ended);
    }
    else
        start (sequencer, voice, note, channel, velocity, until, ties, glide);
}

// A step of a tune made up by luck: made the first time it is come to, then every so often anew.
void OxiOneEngine::inventStep (Pattern& pattern, const Moved& moved, Step& step, std::int64_t count, int voiceLuck) noexcept
{
    const auto& tune = pattern.tune;
    const bool isNew = ! step.isOn();
    const auto falls = [&] (int level, std::uint32_t what) { return luck (count, voiceLuck, what) * (float) Luck::most < (float) level; };
    if (isNew || falls (moved.on (ModTo::newPitch, tune.newPitch, 0, Luck::most), 61))
    {
        const auto scale = pattern.scaleOnRoot();
        const int lowest = pattern.root - pattern.root % 12;
        int all = 0;
        for (int c = 0; c < 12; ++c)
            all += scale.has (lowest + c) ? (int) tune.notes[(size_t) c] : 0;
        if (all == 0)
        {
            step.changeSound ([] (Sound& s) { s.muted = true; }); // no note is allowed
            return;
        }
        int left = (int) (luck (count, voiceLuck, 62) * (float) all), note = 0;
        for (int c = 0; c < 12; ++c)
            if (const int w = scale.has (lowest + c) ? (int) tune.notes[(size_t) c] : 0; (left -= w) < 0)
            {
                note = c;
                break;
            }
        std::array<int, 8> octaves {};
        int numOctaves = 0;
        for (int o = 0; o < 8; ++o)
            if ((tune.octaves >> o) & 1)
                octaves[(size_t) numOctaves++] = o - 3;
        if (numOctaves > 0)
            note += 12 * octaves[(size_t) std::min (numOctaves - 1, (int) (luck (count, voiceLuck, 63) * (float) numOctaves))];
        step.notes = Notes::only (lowest + note);
    }
    if (isNew || falls (moved.on (ModTo::newRhythm, tune.newRhythm, 0, Luck::most), 64))
        step.changeSound ([&] (Sound& s) { s.muted = ! falls (moved.on (ModTo::density, tune.density, 0, Luck::most), 65); });
}

// What a matrix's track does at this tick. False: nothing begins.
bool OxiOneEngine::beginMatrixStep (int sequencer, int row, std::int64_t count)
{
    auto& l = players[(size_t) sequencer].lines[(size_t) row];
    const auto& pattern = now (sequencer);
    const auto& matrix = pattern.matrix[(size_t) row];
    const int voiceLuck = sequencer * numRows + row;
    l.walk.goTo (count, pattern, row, voiceLuck);
    l.step = l.walk.places[Lane::trigger];
    for (size_t k = 0; k < Lane::numKinds; ++k)
        project.lanesAt[(size_t) sequencer][(size_t) row][k] = (std::uint8_t) l.walk.places[k];

    const auto& v = l.walk.values;
    const int type = matrix.pulseType;
    const bool isLast = l.walk.pulse >= l.walk.pulses - 1;
    if (l.walk.pulse == 0)
    {
        l.sound = {};
        l.sound.velocity = v[Lane::velocity];
        l.sound.gate = v[Lane::gate];
        l.sound.glide = v[Lane::glide];
        const bool fills = luck (count, voiceLuck, 91) * 12.0f < (float) project.fill[(size_t) sequencer];
        l.fired = (v[Lane::trigger] != 0 || fills) && v[Lane::retrigger] > 0 && luck (count, voiceLuck, 90) * 100.0f < (float) v[Lane::chance] && wanders (pattern, players[(size_t) sequencer].moved, row, count, voiceLuck, l.sound);
        if (l.fired && l.sound.repeats == 1)
            l.sound.repeats = v[Lane::retrigger];
        const auto& track = pattern.tracks[(size_t) row];
        l.notes = Notes::only (std::clamp (pattern.scaleOnRoot().moved (track.note, v[Lane::note] + l.walk.pitch) + 12 * v[Lane::octave], 0, 127));
        l.climb = {};
        l.climbed = 0;
    }
    if (! l.fired || (l.walk.pulse > 0 && type == Matrix::firstOnly))
    {
        if (! l.fired || l.walk.pulse > 1)
            endTied (sequencer, row, 0);
        return false;
    }
    if (type == Matrix::tied)
    {
        l.sound.gate = isLast ? v[Lane::gate] : (int) gate::tie;
        if (l.walk.pulse > 0)
            l.sound.repeats = 1;
    }
    l.repeatIndex = 0;
    l.repeats = l.sound.repeats;
    l.repeatsLeft = l.repeats - 1;
    l.repeatEvery = l.stepBeats / l.repeats;
    l.repeatAt = l.repeatsLeft > 0 ? l.lastAt + l.repeatEvery : forever;
    return true;
}

// ---- Arpeggios

bool OxiOneEngine::arpeggiates (const Pattern& p) const noexcept
{
    return clock.source().isRunning() && (p.keyArp.type != Arpeggio::off || (project.roll != 0 && p.getMode() != Mode::chord));
}

double OxiOneEngine::arpBeats (const Pattern& p, bool byHand) const noexcept
{
    if (byHand && p.keyArp.type == Arpeggio::off)
        return rollRates[std::min<size_t> ((size_t) std::max (0, project.roll - 1), rollRates.size() - 1)].beats;
    return divisions[std::min<size_t> ((byHand ? p.keyArp : p.gridArp).division, numDivisions - 1)].beats;
}

double OxiOneEngine::arpTime (const Pattern& p, int sequencer, std::int64_t tick, double beats) const noexcept
{
    const double late = tick & 1 ? (double) (std::clamp<int> (p.swing, 10, 90) - 50) * 0.02 : 0.0;
    return players[(size_t) sequencer].origin + ((double) tick + late) * beats + nudgeOf (sequencer);
}

// To the first tick from a moment on. One that has just gone by counts too, since a step may be a little late.
void OxiOneEngine::placeArp (int sequencer, bool byHand, double from) noexcept
{
    auto& player = players[(size_t) sequencer];
    auto& a = byHand ? player.hand : player.grid;
    const auto& pattern = now (sequencer);
    a.beats = arpBeats (pattern, byHand);
    const double grace = byHand ? hair : 0.45 * std::min (a.beats, pattern.tracks[0].beats());
    a.tick = std::max<std::int64_t> (0, (std::int64_t) std::floor ((from - player.origin) / a.beats) - 1);
    while (arpTime (pattern, sequencer, a.tick, a.beats) < from - grace)
        ++a.tick;
    a.at = std::max (from, arpTime (pattern, sequencer, a.tick, a.beats));
}

void OxiOneEngine::playArp (int sequencer, bool byHand)
{
    auto& player = players[(size_t) sequencer];
    auto& a = byHand ? player.hand : player.grid;
    const auto& pattern = now (sequencer);
    const auto& set = byHand ? pattern.keyArp : pattern.gridArp;
    const bool rolls = byHand && set.type == Arpeggio::off;
    const double at = a.at;
    if (a.notes == 0 || at >= a.until - hair || (set.type == Arpeggio::off && ! (rolls && project.roll != 0)))
    {
        a.at = forever;
        a.notes = 0;
        return;
    }
    if (a.beats != arpBeats (pattern, byHand))
    {
        placeArp (sequencer, byHand, at + hair);
        if (a.at > at + 2.0 * hair)
            return;
    }
    if (rolls || arpSounds (set, a.tick))
    {
        const int row = std::min (a.row, pattern.rows() - 1), voiceLuck = sequencer * numRows + row;
        const int gatePercent = rolls ? 50 : player.moved.on (ModTo::arpGate, set.gate, gate::shortest, gate::longest);
        const float accent = rolls ? 0.0f : (float) set.accent * 0.01f * (a.tick % 4 == 0 ? 0.6f : -0.3f);
        const int velocity = std::clamp ((int) std::lround ((float) a.velocity * (1.0f + accent)), 1, 127);
        const double until = at + a.beats * gatePercent * 0.01;
        const auto one = [&] (int note)
        {
            sound (sequencer, row, note, velocity, until, false, false, false, 0.0);
            if (byHand && pattern.getMode() != Mode::chord)
                write (sequencer, row, note, velocity, gatePercent);
        };
        if (rolls)
            for (int i = 0; i < Notes::count (a.notes); ++i)
                one (Notes::at (a.notes, i));
        else
            one (Arpeggio::note (set.type, a.notes, player.moved.on (ModTo::arpOctaves, set.octaves, -7, 7), a.count, voiceLuck));
        ++a.count;
    }
    ++a.tick;
    a.at = std::max (at + hair, arpTime (pattern, sequencer, a.tick, a.beats));
}

// The keys down, or of a chord sequencer the notes of all their chords.
std::uint64_t OxiOneEngine::handNotes (int sequencer) const noexcept
{
    const auto& player = players[(size_t) sequencer];
    const auto& pattern = now (sequencer);
    if (pattern.getMode() != Mode::chord)
        return player.keys;
    std::uint64_t all = 0;
    for (int i = 0; i < Notes::count (player.keys); ++i)
    {
        const auto chord = notesOf (Chord::from (project.handChord), Notes::at (player.keys, i), pattern.scaleOnRoot(), pattern.bass != 0);
        for (int k = 0; k < Notes::count (chord); ++k)
            all = Notes::with (all, Notes::at (chord, k), 8);
    }
    return all;
}

// The voice a note plays on: its line's own, or of a sequencer of chords the one that suits it.
int OxiOneEngine::voiceOf (Player& player, const Pattern& pattern, int row, int note) const noexcept
{
    const auto mode = pattern.getMode();
    if (pattern.rows() > 1)
        return row;
    if (mode == Mode::player) // plays what the file holds
        return voiceFor (player, note, Clip::mostAtOnce);
    return mode == Mode::mono || mode == Mode::stochastic ? 0 : voiceFor (player, note, mode == Mode::chord ? 8 : std::clamp<int> (pattern.voices, 1, pattern.mostNotes()));
}

int OxiOneEngine::voiceFor (Player& player, int note, int numVoices) const noexcept
{
    int best = 0;
    for (int i = 0; i < numVoices; ++i)
    {
        const auto& v = player.voices[(size_t) i];
        if (v.note == note)
            return i;
        const auto& b = player.voices[(size_t) best];
        if ((v.note < 0) != (b.note < 0) ? v.note < 0 : v.since < b.since)
            best = i;
    }
    return best;
}

void OxiOneEngine::start (int sequencer, int voice, int note, int channel, int velocity, double until, bool ties, double glide)
{
    auto& player = players[(size_t) sequencer];
    auto& v = player.voices[(size_t) voice];
    end (v);
    channel = channel & 15;
    v = { note, channel, velocity, until, ties, false, v.strike + 1, ++player.strikes, glide };
    sounding.start (channel, note, [&] (bool on) { listener.noteChanged (channel + 1, note, on, on ? velocity : 0); });
}

void OxiOneEngine::end (Voice& v)
{
    if (v.note < 0)
        return;
    sounding.end (v.channel, v.note, [&] (bool on) { listener.noteChanged (v.channel + 1, v.note, on, 0); });
    v.note = -1;
    v.ties = v.byHand = false;
}

void OxiOneEngine::endTied (int sequencer, int row, std::uint64_t except)
{
    auto& player = players[(size_t) sequencer];
    const bool lineOnly = now (sequencer).rows() > 1;
    if (player.grid.ties && player.grid.notes != except)
        player.grid = {};
    for (int i = 0; i < 8; ++i)
    {
        auto& v = player.voices[(size_t) i];
        if ((! lineOnly || i == row) && v.note >= 0 && v.ties && ! v.byHand && ! Notes::has (except, v.note))
            end (v);
    }
}

void OxiOneEngine::endAll()
{
    for (auto& p : players)
        for (auto& v : p.voices)
            if (! v.byHand)
                end (v);
}

// ---- Keys

void OxiOneEngine::keyDown (int sequencer, int row, int note, int velocity)
{
    auto& player = players[(size_t) sequencer];
    const auto& pattern = now (sequencer);
    const auto mode = pattern.getMode();
    row = std::min (row, pattern.rows() - 1);
    if (arpeggiates (pattern))
    {
        const bool isFresh = player.keys == 0;
        player.keys = Notes::with (player.keys, note, 8);
        auto& a = player.hand;
        a.notes = handNotes (sequencer);
        a.velocity = velocity;
        a.row = row;
        if (isFresh)
            a.count = 0;
        if (a.at == forever)
            placeArp (sequencer, true, beat);
        findNext (sequencer);
        return;
    }
    const auto notes = mode == Mode::chord ? notesOf (Chord::from (project.handChord), note, pattern.scaleOnRoot(), pattern.bass != 0) : Notes::only (note);
    for (int i = 0; i < Notes::count (notes); ++i)
    {
        const int n = Notes::at (notes, i);
        const int voice = voiceOf (player, pattern, row, n);
        const bool onItsOwn = i == 0 && mode == Mode::chord && pattern.bass != 0 && pattern.bassChannel > 0;
        start (sequencer, voice, n, onItsOwn ? pattern.bassChannel - 1 : (int) pattern.tracks[(size_t) row].channel, velocity, forever, false, 0.0);
        player.voices[(size_t) voice].byHand = true;
        player.voices[(size_t) voice].key = note;
    }
    write (sequencer, row, note, velocity);
}

void OxiOneEngine::keyUp (int sequencer, int row, int note)
{
    auto& player = players[(size_t) sequencer];
    if (Notes::has (player.keys, note))
    {
        player.keys = Notes::without (player.keys, note);
        if (project.latch == 0)
            player.hand.notes = handNotes (sequencer);
    }
    for (auto& v : player.voices)
        if (v.byHand && v.key == note)
            end (v);
    writeEnd (sequencer, row, note);
}

void OxiOneEngine::allNotesOff()
{
    for (auto& p : players)
    {
        p.keys = 0;
        p.hand = {};
        for (auto& v : p.voices)
            if (v.byHand)
                end (v);
    }
    handKeys.fill ({});
    stepKeysDown = 0;
}

// Into the pattern: the step nearest to now, or, one at a time, the step the recording has come to.
void OxiOneEngine::write (int sequencer, int row, int note, int velocity, int gateOfItsOwn)
{
    auto& pattern = now (sequencer);
    const auto mode = pattern.getMode();
    if (row >= pattern.rows() || sequencer != project.selected || ! pattern.isRecordable() || (&pattern == &project.plan.playing (0).silence))
        return;
    auto& line = players[(size_t) sequencer].lines[(size_t) row];
    const bool live = project.recording != 0 && clock.source().isRunning(), stepwise = project.stepRecording != 0;
    if (gateOfItsOwn > 0 ? ! live : ! live && ! stepwise)
        return;

    int at = 0, late = 0;
    std::int64_t count = 0;
    const double place = (beat - players[(size_t) sequencer].origin) / beatsOf (pattern, sequencer, row);
    if (stepwise)
        at = std::clamp (project.recordStep.get(), 0, maxSteps - 1);
    else
    {
        count = std::max<std::int64_t> (0, std::llround (place));
        at = stepIn (pattern, sequencer, row, count);
        late = project.recordsLoose != 0 ? std::clamp ((int) std::lround ((place - (double) count) * 100.0), -45, 45) : 0;
        if (count >= line.count)
            line.skip = count; // it is yet to come, and has just been heard
    }
    auto& step = pattern.steps[(size_t) row][(size_t) at];
    const int most = pattern.mostNotes();
    step.notes.change ([&] (std::uint64_t w) { return stepwise && stepKeysDown == 0 ? Notes::only (note) : Notes::with (w, note, most); });
    step.changeSound ([&] (Sound& s) { s.velocity = velocity; s.offset = late; s.muted = false; if (gateOfItsOwn > 0) s.gate = gateOfItsOwn; });
    if (mode == Mode::chord)
        step.chord = project.handChord.get();
    if (gateOfItsOwn > 0)
        return;
    if (stepwise)
        ++stepKeysDown;
    else
        for (auto& k : handKeys)
            if (k.note < 0)
            {
                k = { note, count, place, row };
                break;
            }
}

// A key let go gives its note its length: into the step it ends in, tied over those before that.
void OxiOneEngine::writeEnd (int sequencer, int row, int note)
{
    auto& pattern = now (sequencer);
    if (project.stepRecording != 0 && stepKeysDown > 0 && --stepKeysDown == 0)
    {
        const auto& t = pattern.tracks[(size_t) std::min (row, pattern.rows() - 1)];
        const int next = project.recordStep + 1;
        project.recordStep = next > t.first() + t.length() - 1 ? t.first() : next;
        return;
    }
    for (auto& k : handKeys)
    {
        if (k.note != note)
            continue;
        k.note = -1;
        const size_t line = (size_t) std::min (k.row, pattern.rows() - 1);
        const auto& track = pattern.tracks[line];
        const double lasted = std::clamp ((beat - players[(size_t) sequencer].origin) / beatsOf (pattern, sequencer, (int) line) - k.from, 0.02, (double) track.length());
        const int whole = std::min ((int) std::floor (lasted), track.length() - 1);
        const int most = pattern.mostNotes();
        for (int i = 0; i <= whole; ++i)
        {
            const int at = stepIn (pattern, sequencer, (int) line, k.count + i);
            auto& step = pattern.steps[line][(size_t) at];
            step.notes.change ([&] (std::uint64_t w) { return Notes::with (w, note, most); });
            step.changeSound ([&] (Sound& s) { s.gate = i < whole ? (int) gate::tie : std::clamp ((int) std::lround ((lasted - whole) * 100.0), (int) gate::shortest, (int) gate::longest); });
        }
    }
}

// ---- Every sample

void OxiOneEngine::tick()
{
    const auto run = clock.run();
    if (run.begins)
    {
        if (project.plan.hasNew (0))
            project.plan.take (0);
        run.fromStart ? toStart() : placeAll();
    }
    const bool moved = clock.advance (bay.read (inClock), settings.tempo);
    beat = clock.beat();
    if (run.isGoing)
    {
        if (moved)
        {
            endAll();
            placeAll();
        }
        runSong();
        takePatterns (false);
        for (const bool follows : { false, true }) // a chord is there before those that follow it look for it
            for (int s = 0; s < numSequencers; ++s)
                if (beat + hair >= players[(size_t) s].next && (now (s).leader != 0) == follows)
                    play (s);
    }
    else if (run.ends)
    {
        endAll();
        for (auto& p : players)
            for (auto& l : p.lines)
                l.repeatAt = l.strum.at = forever;
        for (int s = 0; s < numSequencers; ++s)
            placeSong (s); // out of the song, until it plays again
        letControllersGo();
    }
    if (--controlIn <= 0)
    {
        controlIn = std::max (1, (int) (0.001 * sampleRate));
        control();
    }
    driveSockets();
}

// ---- What moves the steps, the sockets and other people's controllers

// The volts at an input, 5 of them the whole of it.
float OxiOneEngine::inputNow (int i) const noexcept
{
    return bay.isCabled (inCv1 + i) ? std::clamp (bay.read (inCv1 + i) / 5.0f, -1.0f, 1.0f) : 0.0f;
}

Moved OxiOneEngine::movedNow (int sequencer) const noexcept
{
    Moved moved;
    addSources (moved, now (sequencer), modTime (sequencer), sequencer);
    for (int i = 0; i < 2; ++i)
        if (const auto& in = project.inputs[(size_t) i]; in.to != 0 && sequencerOf (in) == sequencer)
            moved.add (in.to, inputNow (i) * (float) in.amount * 0.01f);
    return moved;
}

// A thousand times a second: the sockets that carry a lane or an LFO, and the lanes that are being recorded. Controllers go out
// a fifth as often, and only as they change.
void OxiOneEngine::control()
{
    if (! clock.source().isRunning())
        return;
    for (size_t i = 0; i < numCvs; ++i)
        if (const auto& set = project.cvs[i]; set.type >= CvSocket::firstSource && set.sequencer >= 1 && set.sequencer <= numSequencers)
        {
            // A lane gives 0 to 5 volts, or as far below; an LFO, which goes both ways, stands around the middle of it.
            const int from = set.sequencer - 1, source = std::min<int> (set.type - CvSocket::firstSource, numModSources - 1);
            const float v = sourceValue (now (from), source, modTime (from), from);
            auto& s = cvSockets[i];
            s.target = std::clamp ((source >= numModLanes ? 0.5f * (v + 1.0f) : v) * 5.0f + (float) set.offset / 12.0f, -3.0f, 5.0f);
            s.rate = std::abs (s.target - s.volts) / (float) std::max (1, controlIn);
        }
    recordLanes();
    if (--sendIn <= 0)
    {
        sendIn = 5;
        sendControllers();
    }
}

// While REC is on and a lane's knob is being turned, the steps it passes take the knob's value; and for a moment after, so
// that a hand that rests does not leave holes.
void OxiOneEngine::recordLanes()
{
    const int s = project.selected & 7;
    auto& pattern = now (s);
    const auto time = modTime (s);
    for (size_t i = 0; i < numModLanes; ++i)
    {
        auto& lane = pattern.mods[i];
        int at = 0;
        const auto& t = pattern.tracks[0];
        valueOf (lane, time.passed, t.first(), t.length(), 0, &at);
        project.lanesOn[i] = (std::int16_t) at;
        if (const int hand = project.hands[i]; hand != Project::noHand)
        {
            handValue[i] = hand;
            handFor[i] = 300;
            project.hands[i] = (std::int16_t) Project::noHand;
        }
        if (handFor[i] > 0)
        {
            --handFor[i];
            if (project.recording != 0)
                lane.steps[(size_t) at] = (std::int8_t) std::clamp (handValue[i], -100, 100);
        }
    }
}

void OxiOneEngine::sendTo (int sequencer, int place, int what, int value)
{
    auto& last = sent[(size_t) sequencer][(size_t) place];
    if (last.what == what && last.value == value)
        return;
    const auto was = std::exchange (last, { what, value });
    const int channel = (now (sequencer).tracks[0].channel & 15) + 1;
    if (was.what == send::bend && what != send::bend && was.value >= 0)
        listener.controllerChanged (channel, send::bend, send::centre); // the wheel is not left where it was
    if (what != send::nothing)
        listener.controllerChanged (channel, what, value);
}

void OxiOneEngine::sendControllers()
{
    for (int s = 0; s < numSequencers; ++s)
    {
        const auto& p = now (s);
        const auto time = modTime (s);
        const bool silent = settings.muted[(size_t) s];
        const auto put = [&] (int place, int what, float v, int low, int high)
        {
            what = std::min<int> (what, send::count - 1);
            sendTo (s, place, what, what == send::nothing ? -1 : send::valueFor (what, v, low, high));
        };
        for (int i = 0; i < numModLanes; ++i)
        {
            const auto& lane = p.mods[(size_t) i];
            const bool wanted = (lane.sends[0] | lane.sends[1]) != 0 && lane.muted == 0 && ! silent;
            const float v = wanted ? sourceValue (p, i, time, s) : 0.0f;
            for (int k = 0; k < 2; ++k)
                put (2 * i + k, wanted ? (int) lane.sends[(size_t) k] : (int) send::nothing, v, lane.low, lane.high);
        }
        for (int i = 0; i < numLfos; ++i)
        {
            const int what = silent ? 0 : (int) p.lfos[(size_t) i].sends;
            const float v = what != 0 ? sourceValue (p, numModLanes + i, time, s) : 0.0f;
            put (2 * numModLanes + i, what, what == send::bend ? v : 0.5f * (v + 1.0f), 0, 127);
        }
        for (int i = 0; i < 2; ++i)
        {
            const auto& in = project.inputs[(size_t) i];
            const bool mine = sequencerOf (in) == s && bay.isCabled (inCv1 + i);
            put (2 * numModLanes + numLfos + i, mine ? (int) in.sends : (int) send::nothing, inputNow (i) * (float) in.amount * 0.01f, 0, 127);
        }
    }
}

// It has stopped: every wheel back to its middle, and next time everything is sent anew.
void OxiOneEngine::letControllersGo()
{
    for (int s = 0; s < numSequencers; ++s)
        for (int i = 0; i < numSent; ++i)
            sendTo (s, i, send::nothing, -1);
    handFor = {};
}

void OxiOneEngine::driveSockets()
{
    for (size_t i = 0; i < numCvs; ++i)
    {
        auto& s = cvSockets[i];
        const auto& set = project.cvs[i];
        if (const int from = set.sequencer; from >= 1 && from <= numSequencers && set.type < CvSocket::firstSource)
        {
            const auto& v = players[(size_t) from - 1].voices[std::min<size_t> (set.voice, 7)];
            if (v.note >= 0)
            {
                const float to = set.type == CvSocket::velocity ? (float) v.velocity / 127.0f * gateVolts : voltsOf (v.note + set.offset);
                if (to != s.target)
                {
                    s.target = to;
                    const double samples = v.glide > 0.0 && set.type == CvSocket::pitch && clock.beatsPerSample() > 0.0 ? v.glide / clock.beatsPerSample() : 0.0;
                    s.rate = samples > 1.0 ? std::abs (to - s.volts) / (float) samples : 1000.0f;
                }
            }
        }
        s.volts = s.volts < s.target ? std::min (s.target, s.volts + s.rate) : std::max (s.target, s.volts - s.rate);
        bay.write (outCv1 + (int) i, s.volts);
    }
    for (size_t i = 0; i < numGates; ++i)
    {
        auto& s = gateSockets[i];
        const auto& set = project.gates[i];
        bool high = false;
        const std::uint32_t* strike = nullptr;
        if (set.type == GateSocket::clock)
        {
            high = clock.isInFirstPart (1.0 / divisions[std::min<size_t> (set.division, numDivisions - 1)].beats);
        }
        else if (const int whose = set.sequencer; set.type == GateSocket::over)
        {
            high = s.strike.wasHigh();
            if (! clock.source().isRunning() || whose < 1 || whose > numSequencers)
                high = false;
            else if (controlIn == 1)
                high = sourceValue (project.playing.playing ((size_t) whose - 1), std::min<int> (set.voice, numModSources - 1), modTime (whose - 1), whose - 1) * 127.0f > (float) set.threshold;
        }
        else if (const int from = set.sequencer; from >= 1 && from <= numSequencers)
        {
            const auto& v = players[(size_t) from - 1].voices[std::min<size_t> (set.voice, 7)];
            high = v.note >= 0 && (set.type == GateSocket::trig || v.velocity > set.threshold);
            strike = &v.strike;
        }
        high = strike != nullptr ? s.strike.process (high, *strike, sampleRate) : s.strike.hold (high);
        bay.write (outGate1 + (int) i, high != (set.falls != 0) ? gateVolts : 0.0f);
    }
    bay.write (outClock, clock.isInFirstPart (clockRates[std::min<size_t> (project.clockOut, clockRates.size() - 1)].pulses) ? gateVolts : 0.0f);
}
} // namespace omega::oxione
