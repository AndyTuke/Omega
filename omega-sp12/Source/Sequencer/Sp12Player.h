#pragma once

#include "Sequencer/Sp12Memory.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace omega::sp12
{
// Goes through the chosen segment round and round, or through a song's steps, one tick at a time. What is chosen while it
// plays waits for the end of the segment.
class Sp12Player
{
public:
    void start (const Memory& m, bool recording) noexcept
    {
        *this = {};
        records = recording;
        playsSong = m.playsSong != 0 && ! recording;
        if (playsSong)
        {
            enter (m, m.song);
            place = m.currentSong().first - 1;
        }
    }
    void setRecording (bool on) noexcept { records = on; }
    void useTempo (double tenths) noexcept { setTempo (tenths); } // by hand, for as long as it plays

    // The next tick is this many into the music.
    void placeAt (const Memory& m, std::int64_t ticks, bool recording) noexcept
    {
        start (m, recording);
        if (ticks < 0)
        {
            waits = -ticks;
            return;
        }
        if (! next (m))
            return;
        if (! playsSong)
            ticks %= m.segments[(std::size_t) now].ticks;
        for (auto length = (std::int64_t) m.segments[(std::size_t) now].ticks; ticks >= length; length = m.segments[(std::size_t) now].ticks)
        {
            changeTempo (length);
            ticks -= length;
            if (! next (m))
                return;
        }
        changeTempo (ticks);
        at = (std::uint32_t) ticks;
        stands = true;
    }

    // Goes on by a tick. False before the beginning and after the end.
    bool advance (const Memory& m) noexcept
    {
        fresh = false;
        if (ended)
            return false;
        if (waits > 0)
        {
            --waits;
            return false;
        }
        changeTempo (1);
        if (stands)
            stands = false;
        else if (now < 0 || ++at >= m.segments[(std::size_t) now].ticks)
        {
            if (! next (m))
                return false;
        }
        fresh = at == 0;
        return true;
    }

    bool hasEnded() const noexcept { return ended; }
    bool isAtStart() const noexcept { return fresh; } // of a segment, for the tick just played
    bool isSong() const noexcept { return playsSong; }
    int segment() const noexcept { return now; }      // the one playing, or -1
    int song() const noexcept { return songNow; }
    int step() const noexcept { return std::max (place, 0); }
    std::uint32_t tick() const noexcept { return at; }
    double tempo() const noexcept { return tempoNow; } // the song's, in tenths; 0 for the panel's
    int trigger() const noexcept { return triggerNow; }
    int takeMix() noexcept { return std::exchange (mixWanted, -1); } // the song has come to a change of mix

private:
    bool end() noexcept { ended = true; now = -1; return false; }
    void enter (const Memory& m, int song) noexcept
    {
        songNow = song;
        place = repeatFrom = -1;
        roundsLeft = -1;
        setTempo (m.songs[(std::size_t) song].tempo);
    }
    void setTempo (double t) noexcept
    {
        tempoNow = t;
        ticksLeft = 0;
    }
    void changeTempo (std::int64_t ticks) noexcept
    {
        const auto some = std::min (ticks, ticksLeft);
        tempoNow = std::clamp (tempoNow + perTick * (double) some, (double) slowest, (double) fastest);
        ticksLeft -= some;
    }

    bool next (const Memory& m) noexcept
    {
        at = 0;
        if (! playsSong)
        {
            now = m.segment;
            return m.segments[(std::size_t) now].recorded != 0 || records ? true : end();
        }
        for (int seen = 0; seen < 4 * maxSteps; ++seen)
        {
            const auto& s = m.songs[(std::size_t) songNow];
            const auto e = ++place < s.count ? s.steps[(std::size_t) place] : Step { Step::end };
            switch (e.kind)
            {
                case Step::segment: now = e.number; return true;
                case Step::repeat:
                    repeatFrom = place;
                    roundsLeft = -1;
                    break;
                case Step::endRepeat:
                    if (repeatFrom < 0) // it was started in the middle
                        break;
                    roundsLeft = roundsLeft < 0 ? e.number - 1 : roundsLeft - 1;
                    if (roundsLeft > 0)
                        place = repeatFrom;
                    else
                        repeatFrom = roundsLeft = -1;
                    break;
                case Step::mix: mixWanted = e.number; break;
                case Step::tempo:
                    if (e.beats == 0)
                        setTempo (std::clamp (tempoNow + 10.0 * e.number, (double) slowest, (double) fastest));
                    else
                    {
                        ticksLeft = (std::int64_t) e.beats * ticksPerBeat;
                        perTick = 10.0 * e.number / (double) ticksLeft;
                    }
                    break;
                case Step::subSong:
                {
                    const Return here { songNow, place, tempoNow };
                    enter (m, e.number);
                    back = here; // one deep, as the original: a song called from there never comes back further than this
                    break;
                }
                case Step::trigger: triggerNow = e.number; break;
                case Step::loop: place = -1; break;
                case Step::link: enter (m, e.number); break;
                case Step::end:
                    if (back.song < 0)
                        return end();
                    enter (m, back.song);
                    place = back.step;
                    setTempo (back.tempo);
                    back = {};
                    break;
                default: break;
            }
        }
        return end(); // a song without a segment
    }

    struct Return { int song = -1, step = 0; double tempo = 1200.0; };
    Return back;
    bool playsSong = false, records = false, ended = false, stands = false, fresh = false;
    int now = -1, songNow = 0, place = -1, repeatFrom = -1, roundsLeft = -1, mixWanted = -1, triggerNow = 0;
    double tempoNow = 0.0, perTick = 0.0;
    std::int64_t ticksLeft = 0, waits = 0;
    std::uint32_t at = 0;
};
} // namespace omega::sp12
