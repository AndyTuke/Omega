#pragma once

#include <Sequencer/BassLinePatterns.h>
#include <Sequencer/TimelineLock.h>

#include <cstdint>
#include <utility>

namespace omega::bassline
{
// The keys of both machines. The first thirteen are the keyboard; its white ones are the selector's 1 to 8 as well.
enum Key { keyLowC = 0, keyHighC = 12, keyClear, keyStart, keyPitch, keyFunction, keyTime, keyBack, keyWrite, keyDown, keyUp, keyAccent, keySlide,
           keyRandom, numPanelKeys }; // CLEAR and START together
inline constexpr std::array<int, 8> whiteKeys { 0, 2, 4, 5, 7, 9, 11, 12 };
constexpr int numberOf (int key) // 1 to 8 for a white key, 0 for any other
{
    for (int i = 0; i < 8; ++i)
        if (whiteKeys[(size_t) i] == key)
            return i + 1;
    return 0;
}
// The lights: bits 0 to 12 are the keyboard's.
enum Light { lightNormal = 13, lightPitch, lightTime, lightStart, lightDown, lightUp, lightAccent, lightSlide, numLights };

// What the keys do and what plays next: patterns written as two lists, notes and then their timing, chains of patterns, and
// tracks made of them. The choosing of patterns is the host's parameters', so the panel sets those itself when
// keysChoosePatterns() says so. No clock and no sound: the engine calls advance() at every step.
class BassLineSequencer
{
public:
    struct Panel { int mode = 2, position = 0, pattern = 0, last = 0; }; // last: 1 to 8 ends a chain, 0 for none

    // What a step does to the voice.
    struct Step
    {
        bool sounds = false, starts = false, slides = false, accented = false, holds = false; // holds: up to the next step
        int semitones = 0;    // from the low C
        int click = 0;        // the metronome: 1 a beat, 2 the first
    };

    Memory& memory() noexcept { return stored; }
    const Memory& memory() const noexcept { return stored; }
    void setMemory (const Memory& m) noexcept { stored = m; ++edits; if (! moving) toFirst(); }
    unsigned editCounter() const noexcept { return edits; }

    void setPanel (const Panel& p) noexcept
    {
        const bool modeChanged = p.mode != panel.mode, moved = p.position != panel.position || p.pattern != panel.pattern || p.last != panel.last;
        panel = p;
        if (modeChanged)
        {
            screen = Screen::normal;
            functionHeld = moves = tapping = ending = false;
            writeAt = 0;
        }
        if (modeChanged || moved)
        {
            shown = -1;
            cursor = 0;
            if (! moving)
                toFirst();
        }
    }
    void setMoving (bool on) noexcept
    {
        if (std::exchange (moving, on) && ! on)
        {
            tapping = false;
            toFirst();
        }
    }
    void toFirst() noexcept { bar = step = 0; fresh = true; sliding = sounding = false; now = barAt (0); }
    void transposeTo (int semitones) noexcept { transpose = std::clamp (semitones, -24, 24); }

    // ---- Playing

    Step advance() noexcept
    {
        if (std::exchange (fresh, false))
            now = barAt (bar = 0);
        else if (++step >= pattern().steps())
        {
            step = 0;
            bar = (bar + 1) % numBars();
            now = barAt (bar);
        }
        return play();
    }

    // The song has jumped: so many steps have been played since its start.
    void placeAt (std::int64_t stepsPlayed) noexcept
    {
        int whole = 0;
        for (int b = 0; b < numBars(); ++b)
            whole += patternOf (barAt (b)).steps();
        int left = TimelineLock::wrap (stepsPlayed, std::max (1, whole));
        for (bar = 0; bar < numBars(); ++bar)
        {
            now = barAt (bar);
            if (left < pattern().steps())
                break;
            left -= pattern().steps();
        }
        step = left;
        fresh = sliding = sounding = false;
    }

    bool hasTriplets() const noexcept { return pattern().triplets != 0; }
    int playingStep() const noexcept { return fresh ? -1 : step; }
    int playingBar() const noexcept { return bar; }
    int playingPattern() const noexcept { return now.pattern; }

    // ---- The keys

    bool keysChoosePatterns() const noexcept { return screen == Screen::normal && ! functionHeld && ! moves && panel.mode != 1; }

    void press (int key, double throughStep = 0.0) noexcept
    {
        if (key == keyFunction)
        {
            functionHeld = screen == Screen::normal ? ! functionHeld : false;
            number = 0;
            counting = false;
            tapping = moves = false;
            screen = Screen::normal;
            return;
        }
        if (key == keyPitch)
        {
            functionHeld = false;
            if (writing())
                open (Screen::pitch);
            else
                moves = ! moves;
            return;
        }
        if (key == keyTime)
        {
            functionHeld = false;
            if (writing())
                screen == Screen::time ? (void) (screen = Screen::normal) : open (Screen::time);
            return;
        }
        if (moves && key <= keyHighC) // PITCH MODE held: the pattern in another key, from its next start
        {
            transpose = key;
            moves = false;
            return;
        }
        if (key == keyRandom)
        {
            if (writing())
                change() = randomPattern (dice, edited().steps(), edited().triplets != 0);
            return;
        }
        if (key == keyClear)
            return clear();
        if (functionHeld)
            return pressWithFunction (key);
        if (screen == Screen::pitch)
            return writeNote (key);
        if (screen == Screen::time)
            return writeTime (key);
        if (key == keyWrite)
        {
            if (tapping)
                tap (throughStep);
            else if (panel.mode == 0)
                writeBar();
        }
    }
    void release (int key) noexcept
    {
        if (key == keyWrite)
            tapHeld = false;
    }

    // A note to hear while the pattern stands still: the one just entered or gone to.
    bool takeHeard (Note& note) noexcept { note = heard; return std::exchange (hears, false); }

    std::uint32_t lights (bool blink) const noexcept
    {
        std::uint32_t on = moving ? bit (lightStart) : 0;
        const auto& p = edited();
        if (screen == Screen::pitch)
        {
            on |= bit (lightPitch);
            const int at = shown >= 0 ? shown : cursor;
            const auto& n = p.notes[(size_t) std::min (at, numSteps - 1)];
            if (shown >= 0)
                on |= bit (n.key);
            const int octave = shown >= 0 ? n.octave : entryOctave;
            on |= (octave == 0 ? bit (lightDown) : octave == 2 ? bit (lightUp) : 0) | (n.accent ? bit (lightAccent) : 0) | (n.slide ? bit (lightSlide) : 0);
            return on;
        }
        if (screen == Screen::time)
        {
            on |= bit (lightTime);
            if (shown >= 0)
                on |= bit (p.times[(size_t) shown] == Time::note ? lightDown : p.times[(size_t) shown] == Time::tie ? lightUp : lightAccent);
            return on;
        }
        if (! functionHeld || blink)
            on |= bit (lightNormal);
        if (moves)
            return on | bit (whiteOrBlack (transpose)) | (blink ? bit (lightPitch) : 0);
        const int chosen = panel.mode == 1 || (moving && panel.mode != 0) ? now.pattern : panel.pattern;
        if (panel.last > 0 && panel.mode != 1)
            for (int i = std::min (panel.pattern % 8, panel.last - 1); i <= std::max (panel.pattern % 8, panel.last - 1); ++i)
                on |= bit (whiteKeys[(size_t) i]);
        const auto lamp = bit (whiteKeys[(size_t) (chosen % 8)]);
        on = blink ? on | lamp : on & ~lamp;
        on |= bit (chosen < 8 ? lightAccent : lightSlide) | (p.triplets ? bit (lightUp) : 0);
        return on;
    }

    // For the tests.
    int barToWrite() const noexcept { return writeAt; }
    bool isTapping() const noexcept { return tapping; }

private:
    enum class Screen { normal, pitch, time };
    static constexpr std::uint32_t bit (int light) noexcept { return 1u << light; }
    static constexpr int whiteOrBlack (int semitones) noexcept { return semitones == 12 ? 12 : ((semitones % 12) + 12) % 12; }
    bool writing() const noexcept { return panel.mode == 3; }
    int groupNow() const noexcept { return std::clamp (panel.position / 2, 0, numGroups - 1); }
    Track& track() noexcept { return stored.tracks[(size_t) panel.position]; }
    const Track& track() const noexcept { return stored.tracks[(size_t) panel.position]; }
    const Pattern& edited() const noexcept { return stored.patterns[(size_t) groupNow()][(size_t) panel.pattern]; }
    Pattern& change() noexcept { ++edits; return stored.patterns[(size_t) groupNow()][(size_t) panel.pattern]; }
    const Pattern& patternOf (const Bar& b) const noexcept { return stored.patterns[(size_t) groupNow()][(size_t) (b.pattern % patternsPerGroup)]; }
    const Pattern& pattern() const noexcept { return patternOf (now); }

    int numBars() const noexcept
    {
        if (panel.mode == 1)
            return track().size();
        return panel.last > 0 && panel.mode != 0 ? std::abs (panel.last - 1 - panel.pattern % 8) + 1 : 1;
    }
    Bar barAt (int index) const noexcept
    {
        if (panel.mode == 1)
            return track().bars[(size_t) std::min (index, track().size() - 1)];
        const int first = numBars() > 1 ? std::min (panel.pattern % 8, panel.last - 1) + panel.pattern / 8 * 8 : panel.pattern;
        return { (std::uint8_t) (first + index), 0 };
    }

    Step play() noexcept
    {
        const auto& p = pattern();
        Step out;
        if (tapping)
        {
            const int beat = p.triplets ? 3 : 4;
            out.click = step == 0 ? 2 : step % beat == 0 ? 1 : 0;
            if (tapHeld)
                change().times[(size_t) step] = Time::tie;
        }
        const auto next = step + 1 < p.steps() ? p.times[(size_t) step + 1] : Time::note;
        const auto time = p.times[(size_t) step];
        if (time == Time::rest)
        {
            sounding = sliding = false;
            return out;
        }
        if (time == Time::note)
        {
            const auto& n = p.notes[(size_t) p.countBefore (step)];
            out.starts = ! (sounding && sliding);
            out.slides = sounding && sliding;
            last = n;
            sounding = true;
            sliding = n.slide != 0;
        }
        out.sounds = sounding;
        out.accented = last.accent != 0;
        out.semitones = last.semitones() + (panel.mode == 1 ? now.transpose : 0) + transpose;
        out.holds = sounding && (sliding || next == Time::tie);
        return out;
    }

    void open (Screen s) noexcept { screen = s; cursor = 0; shown = -1; entryOctave = 1; tapping = false; }

    void writeNote (int key) noexcept
    {
        const int steps = edited().steps();
        if (key <= keyHighC)
        {
            auto& n = change().notes[(size_t) cursor];
            n = { (std::uint8_t) key, (std::uint8_t) entryOctave, 0, 0 };
            hear (n);
            shown = cursor++;
        }
        else if (key == keyWrite)
        {
            hear (edited().notes[(size_t) cursor]);
            shown = cursor++;
        }
        else if (key == keyBack)
        {
            cursor = shown >= 0 ? shown : std::max (0, cursor - 1);
            shown = -1;
            return;
        }
        else if (key == keyDown || key == keyUp)
        {
            const int wanted = key == keyDown ? 0 : 2;
            entryOctave = (shown >= 0 ? edited().notes[(size_t) shown].octave : entryOctave) == wanted ? 1 : wanted;
            if (shown >= 0) // the note just entered too, as a mouse cannot hold this key while it presses another
            {
                change().notes[(size_t) shown].octave = (std::uint8_t) entryOctave;
                hear (edited().notes[(size_t) shown]);
            }
            return;
        }
        else if (shown >= 0 && (key == keyAccent || key == keySlide))
        {
            auto& n = change().notes[(size_t) shown];
            auto& mark = key == keyAccent ? n.accent : n.slide;
            mark = mark ? 0 : 1;
            return;
        }
        if (cursor >= steps) // round to the first; the last one can still be marked
            cursor = 0;
    }

    void writeTime (int key) noexcept
    {
        const int steps = edited().steps();
        if (key == keyBack)
        {
            cursor = shown >= 0 ? shown : std::max (0, cursor - 1);
            shown = -1;
            return;
        }
        if (key == keyDown || key == keyUp || key == keyAccent)
            change().times[(size_t) cursor] = key == keyDown ? Time::note : key == keyUp ? Time::tie : Time::rest;
        else if (key != keyWrite)
            return;
        shown = cursor++;
        if (cursor >= steps)
        {
            cursor = 0;
            if (key != keyWrite) // every step has its time: done
                screen = Screen::normal;
        }
    }

    void pressWithFunction (int key) noexcept
    {
        if (writing())
        {
            if (key == keyDown) // STEP, pressed as many times as the pattern is to have steps
                change().length = (std::uint8_t) (std::exchange (counting, true) ? edited().steps() % numSteps + 1 : 1);
            else if (key == keyUp)
                change().triplets ^= 1;
            else if (key == 8)
                copied = edited();
            else if (key == 10)
                change() = copied;
            else if (key == 1)
                change() = Pattern();
            return;
        }
        if (panel.mode != 0)
            return;
        // TRACK WRITE: the selector's numbers find a bar; DEL takes it out, INS puts the chosen pattern in before it.
        const int digit = numberOf (key) > 0 ? numberOf (key) : key == keyDown ? 9 : key == keyUp ? 0 : -1;
        auto& t = track();
        if (digit >= 0)
            number = std::min (maxBars, (number % 10) * 10 + digit + number / 100 * 100);
        else if (key == keyAccent || key == keySlide)
            number = number % 100 + (key == keyAccent ? 100 : 200);
        else if (key == 1 && t.size() > 1)
        {
            std::copy (t.bars.begin() + writeAt + 1, t.bars.end(), t.bars.begin() + writeAt);
            t.length = (std::uint8_t) (t.size() - 1);
            ++edits;
        }
        else if (key == 3 && t.size() < maxBars)
        {
            std::copy_backward (t.bars.begin() + writeAt, t.bars.end() - 1, t.bars.end());
            t.bars[(size_t) writeAt] = barChosen();
            t.length = (std::uint8_t) (t.size() + 1);
            ++edits;
        }
        if (number > 0)
            writeAt = std::min (number, t.size()) - 1;
        writeAt = std::min (writeAt, t.size() - 1);
    }

    void clear() noexcept
    {
        functionHeld = false;
        if (writing())
        {
            if (moving && screen == Screen::normal) // the metronome: tap the timing in
                tapping = true;
            change().times.fill (Time::rest);
            if (! moving)
                change().notes = {};
            return;
        }
        if (panel.mode == 0 && moving && writeAt > 0)
            ending = true; // the next WRITE is the last
        else
        {
            writeAt = 0;
            toFirst();
        }
    }
    void tap (double throughStep) noexcept
    {
        const int steps = pattern().steps(), at = throughStep < 0.6 || fresh ? step : (step + 1) % steps;
        change().times[(size_t) at] = Time::note;
        tapHeld = true;
        hear (edited().notes[(size_t) edited().countBefore (at)]);
    }
    Bar barChosen() const noexcept { return { (std::uint8_t) panel.pattern, (std::uint8_t) std::clamp (transpose, 0, 12) }; }
    void writeBar() noexcept
    {
        auto& t = track();
        t.bars[(size_t) writeAt] = barChosen();
        transpose = 0; // it is the bar's now, not the whole machine's
        ++writeAt;
        const bool atEnd = std::exchange (ending, false);
        t.length = (std::uint8_t) (atEnd || writeAt > t.size() ? writeAt : t.size());
        if (atEnd || writeAt >= maxBars)
            writeAt = 0;
        ++edits;
    }
    void hear (const Note& n) noexcept { heard = n; hears = true; }

    Memory stored = startingMemory();
    unsigned edits = 0;
    Panel panel;
    Screen screen = Screen::normal;
    bool moving = false, fresh = true, sliding = false, sounding = false;
    int bar = 0, step = 0, transpose = 0;
    Bar now;
    Note last, heard;
    bool hears = false, functionHeld = false, moves = false, tapping = false, tapHeld = false, ending = false, counting = false;
    int cursor = 0, shown = -1, entryOctave = 1, writeAt = 0, number = 0;
    Pattern copied;
    Random dice { 0x7d3b11u };
};
} // namespace omega::bassline
