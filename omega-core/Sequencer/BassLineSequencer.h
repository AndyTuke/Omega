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
    void setMemory (const Memory& m) noexcept { stored = m; ++edits; arrive (false); if (! moving) toFirst(); }
    unsigned editCounter() const noexcept { return edits; }

    void setPanel (const Panel& p) noexcept
    {
        const bool modeChanged = p.mode != panel.mode, otherTrack = p.position != panel.position, otherPattern = p.pattern != panel.pattern;
        const bool moved = otherTrack || otherPattern || p.last != panel.last;
        panel = p;
        if (modeChanged)
        {
            screen = Screen::normal;
            functionHeld = moves = tapping = jumps = false;
        }
        if (modeChanged || otherTrack)
        {
            ending = false;
            writeAt = firstBar = 0;
            arrive (false);
        }
        else if (otherPattern)
            choose();
        if (otherPattern)
            transpose = 0; // another pattern plays as it was written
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
    void toFirst() noexcept { step = 0; fresh = true; jumps = sliding = sounding = false; begin (startBar()); }
    // From a keyboard, and at once; a bar being written takes it as its own.
    void transposeTo (int semitones) noexcept
    {
        if (panel.mode == 0)
            pending.transpose = (std::uint8_t) std::clamp (semitones, 0, 12);
        else
            keyboard = std::clamp (semitones, -24, 24);
    }

    // ---- Playing

    Step advance() noexcept
    {
        if (std::exchange (fresh, false))
            begin (startBar());
        else if (++step >= pattern().steps())
        {
            step = 0;
            const int sign = stored.signs[(size_t) panel.position];
            begin (std::exchange (jumps, false) && sign > 0 && sign <= numBars() ? sign - 1 : (bar + 1) % numBars());
        }
        return play();
    }

    // The song has jumped: so many steps have been played since its start.
    void placeAt (std::int64_t stepsPlayed) noexcept
    {
        begin (0);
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
            showing = 0;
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
            if (panel.mode == 0)
                pending.transpose = (std::uint8_t) key;
            else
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
        if (functionHeld && ofTracks() && (key == keyClear || key == keyBack)) // which bar is the last, or has the sign
        {
            showing = key == keyClear ? track().size() : stored.signs[(size_t) panel.position];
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
            else if (panel.mode == 1)
                jumps = moving; // D.S.: back to the sign when this bar ends
        }
        else if (panel.mode == 0 && key == keyBack) // the sign on this bar, or off it again; a track has one
        {
            auto& sign = stored.signs[(size_t) panel.position];
            const auto here = (std::uint8_t) (std::min (writeAt, track().size() - 1) + 1);
            sign = sign == here ? 0 : here;
            ++edits;
        }
        else if (panel.mode == 0 && (numberOf (key) > 0 || key == keyAccent || key == keySlide))
            choose(); // the same pattern again counts as choosing it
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
            return on | bit (whiteOrBlack (panel.mode == 0 ? pending.transpose : transpose)) | (blink ? bit (lightPitch) : 0);
        if (functionHeld && ofTracks())
            return on | numberLights (blink);
        const int chosen = panel.mode == 0 ? pending.pattern : panel.mode == 1 || moving ? now.pattern : panel.pattern;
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
    bool ofTracks() const noexcept { return panel.mode < 2; }
    int groupNow() const noexcept { return std::clamp (panel.position / 2, 0, numGroups - 1); }
    Track& track() noexcept { return stored.tracks[(size_t) panel.position]; }
    const Track& track() const noexcept { return stored.tracks[(size_t) panel.position]; }
    const Pattern& edited() const noexcept { return stored.patterns[(size_t) groupNow()][(size_t) panel.pattern]; }
    Pattern& change() noexcept { ++edits; return stored.patterns[(size_t) groupNow()][(size_t) panel.pattern]; }
    const Pattern& patternOf (const Bar& b) const noexcept { return stored.patterns[(size_t) playedGroup][(size_t) (b.pattern % patternsPerGroup)]; }
    const Pattern& pattern() const noexcept { return patternOf (now); }

    int startBar() const noexcept { return panel.mode == 1 ? std::min (firstBar, track().size() - 1) : 0; }
    // A bar starts: only now do another group and another key come in.
    void begin (int index) noexcept
    {
        playedGroup = groupNow();
        shift = transpose;
        now = barAt (bar = index);
    }
    // TRACK WRITE has come to a bar: what stands in it plays, or after the last the pattern chosen. goesOn: written up to here,
    // so the next WRITE puts another in without a pattern being chosen again.
    void arrive (bool goesOn) noexcept
    {
        const auto& t = track();
        const bool written = t.size() > 1 && writeAt < t.size();
        pending = written ? t.bars[(size_t) writeAt] : Bar { (std::uint8_t) panel.pattern, 0 };
        touched = ! written && (goesOn || t.size() == 1);
    }
    Bar barStored() const noexcept { return writeAt < track().size() ? track().bars[(size_t) writeAt] : Bar { (std::uint8_t) panel.pattern, 0 }; }
    void choose() noexcept
    {
        pending = { (std::uint8_t) panel.pattern, 0 };
        touched = true;
    }
    // A bar's number on the selector's lamps: hundreds and tens stay on, the last digit flashes.
    std::uint32_t numberLights (bool blink) const noexcept
    {
        const int shownBar = showing > 0 ? showing : panel.mode == 0 ? writeAt + 1 : bar + 1;
        const auto digit = [] (int d) { return bit (d == 0 ? (int) lightUp : d == 9 ? (int) lightDown : whiteKeys[(size_t) (d - 1)]); };
        const int tens = shownBar / 10 % 10;
        std::uint32_t on = shownBar >= 200 ? bit (lightSlide) : shownBar >= 100 ? bit (lightAccent) : 0;
        if (tens > 0)
            on |= digit (tens);
        return blink ? on | digit (shownBar % 10) : on & ~digit (shownBar % 10);
    }

    int numBars() const noexcept
    {
        if (panel.mode == 1)
            return track().size();
        return panel.last > 0 && panel.mode != 0 ? std::abs (panel.last - 1 - panel.pattern % 8) + 1 : 1;
    }
    Bar barAt (int index) const noexcept
    {
        if (panel.mode == 0)
            return pending;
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
        out.semitones = last.semitones() + now.transpose + shift + keyboard;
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
        if (! ofTracks() || (panel.mode == 1 && moving))
            return;
        // The selector's numbers find a bar, to play from or to write at. In TRACK WRITE, DEL takes it out and INS puts the
        // chosen pattern in before it. The sign stays where it is, as on the original.
        showing = 0;
        const int digit = numberOf (key) > 0 ? numberOf (key) : key == keyDown ? 9 : key == keyUp ? 0 : -1;
        const bool writes = panel.mode == 0;
        auto& t = track();
        if (digit >= 0)
            number = std::min (maxBars, (number % 10) * 10 + digit + number / 100 * 100);
        else if (key == keyAccent || key == keySlide)
            number = number % 100 + (key == keyAccent ? 100 : 200);
        else if (writes && key == 1 && t.size() > 1)
        {
            std::copy (t.bars.begin() + writeAt + 1, t.bars.end(), t.bars.begin() + writeAt);
            t.length = (std::uint8_t) (t.size() - 1);
            ++edits;
        }
        else if (writes && key == 3 && t.size() < maxBars)
        {
            std::copy_backward (t.bars.begin() + writeAt, t.bars.end() - 1, t.bars.end());
            t.bars[(size_t) writeAt] = { (std::uint8_t) panel.pattern, 0 };
            t.length = (std::uint8_t) (t.size() + 1);
            ++edits;
        }
        int& place = writes ? writeAt : firstBar;
        if (number > 0)
            place = std::min (number, t.size()) - 1;
        place = std::min (place, t.size() - 1);
        arrive (false);
        if (! moving)
            toFirst();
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
            writeAt = firstBar = 0;
            arrive (false);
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
    // WRITE / NEXT: on to the next bar. Only what was chosen or moved goes into a track, so stepping through one changes nothing.
    void writeBar() noexcept
    {
        auto& t = track();
        const int before = t.size();
        if (! touched && ! ending && pending == barStored())
        {
            writeAt = writeAt + 1 < before ? writeAt + 1 : 0;
            arrive (false);
            return;
        }
        t.bars[(size_t) writeAt] = pending;
        const bool goesOn = writeAt >= before || before == 1;
        ++writeAt;
        const bool atEnd = std::exchange (ending, false);
        t.length = (std::uint8_t) (atEnd || writeAt > t.size() ? writeAt : t.size());
        if (atEnd || writeAt >= maxBars)
            writeAt = 0;
        arrive (goesOn);
        ++edits;
    }
    void hear (const Note& n) noexcept { heard = n; hears = true; }

    Memory stored = startingMemory();
    unsigned edits = 0;
    Panel panel;
    Screen screen = Screen::normal;
    bool moving = false, fresh = true, sliding = false, sounding = false;
    int bar = 0, step = 0, playedGroup = 0;
    int transpose = 0, shift = 0, keyboard = 0;         // chosen with PITCH MODE, the same as it plays now, and from a keyboard
    Bar now, pending;                                   // pending: what TRACK WRITE has for the bar it is at
    bool touched = true, jumps = false;                 // jumps: D.S. was pressed
    int firstBar = 0, showing = 0;                      // where TRACK PLAY starts; a bar's number asked for
    Note last, heard;
    bool hears = false, functionHeld = false, moves = false, tapping = false, tapHeld = false, ending = false, counting = false;
    int cursor = 0, shown = -1, entryOctave = 1, writeAt = 0, number = 0;
    Pattern copied;
    Random dice { 0x7d3b11u };
};
} // namespace omega::bassline
