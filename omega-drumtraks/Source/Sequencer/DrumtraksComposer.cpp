#include "Sequencer/DrumtraksComposer.h"

#include <algorithm>
#include <utility>

namespace omega::drumtraks
{
namespace
{
constexpr int round100 (int n) noexcept { return (n + 100) % 100; }
std::uint8_t byte (int n) noexcept { return (std::uint8_t) n; }

void writeNumber (Display4& d, int place, int number) noexcept
{
    d[(size_t) place] = (char) ('0' + number / 10 % 10);
    d[(size_t) place + 1] = (char) ('0' + number % 10);
}
void writeWord (Display4& d, int place, char a, char b) noexcept
{
    d[(size_t) place] = a;
    d[(size_t) place + 1] = b;
}
} // namespace

void DrumtraksComposer::go (Function f) noexcept
{
    now = f;
    typed = -1;
    change = 0;
    pending = false;
}

void DrumtraksComposer::stopped() noexcept
{
    if (isOfRecording (now))
        go (patternNumber);
}

void DrumtraksComposer::showFor (const Memory& m) noexcept
{
    go (m.playsSong != 0 ? songNumber : patternNumber);
    place = 0;
}

DrumtraksComposer::Answer DrumtraksComposer::toSongs (Memory& m, bool songs) noexcept
{
    go (songs ? songNumber : patternNumber);
    m.playsSong = songs ? 1 : 0;
    return { true, true };
}

DrumtraksComposer::Answer DrumtraksComposer::press (Key key, bool together, Memory& m, bool running, int tempo) noexcept
{
    if (key <= key9)
        return digit (key - key0, m);
    switch (key)
    {
        case keyLess: case keyMore:
            showsMemory = together;
            return together ? Answer {} : step (key == keyMore ? 1 : -1, m, running);

        case keySongs:
            if (! isOfSongs (now))
                return toSongs (m, true);
            if (isBuilding (now))
            {
                const int left = place;
                const auto next = now == deleteStep ? buildPattern : (Function) (now + 1);
                go (next);
                place = left;
                if (place < m.songAt (m.song).count) // a change that is there already is where choosing one begins
                    if (const auto s = m.songAt (m.song).steps[(size_t) place];
                        (now == buildVolume && s.kind() == Step::Kind::volume) || (now == buildTempo && s.kind() == Step::Kind::tempo))
                        change = s.change();
            }
            else
                go (now == buildSong ? songNumber : (Function) (now + 1));
            return {};

        case keyPatterns:
            if (isOfSongs (now))
                return toSongs (m, false);
            if (running && isOfRecording (now)) // round its three until RUN/STOP
                go (now == errorCorrect ? recordMode : (Function) (now + 1));
            else
                go (now == copyPattern ? patternNumber : (Function) (now + 1));
            return {};

        case keyEnter: return enter (m);

        case keySlower: case keyFaster:
            if (setsSongTempo() && m.song < numSongs)
            {
                auto& own = m.songs[m.song].initialTempo;
                own = byte (own == 0 ? tempo + 1 : std::clamp (own + (key == keyFaster ? 1 : -1), 1, numTempos));
                return { true, false };
            }
            showsTempo = true;
            return {};

        default: return {};
    }
}

void DrumtraksComposer::release (Key key) noexcept
{
    if (key == keyLess || key == keyMore)
        showsMemory = false;
    if (key == keySlower || key == keyFaster)
        showsTempo = false;
}

// A digit. Most numbers have two, and count once the second is there.
DrumtraksComposer::Answer DrumtraksComposer::digit (int d, Memory& m) noexcept
{
    if (setsSongTempo())
    {
        if (d != 0 || m.song >= numSongs)
            return {};
        m.songs[m.song].initialTempo = 0;
        return { true, false };
    }
    const bool takesDigits = now == songNumber || now == eraseSong || now == copySong || now == buildPattern || now == patternNumber
                          || now == timeSignature || now == numMeasures || now == erasePattern || now == copyPattern;
    if (! takesDigits)
        return {};
    if (typed < 0)
    {
        typed = d;
        return {};
    }
    const int number = 10 * std::exchange (typed, -1) + d;
    switch (now)
    {
        case songNumber:    m.song = byte (number); return { true, false };
        case patternNumber: m.pattern = byte (number); return { true, false };

        case eraseSong:
            if (number < numSongs)
                m.songs[(size_t) number] = {};
            m.song = byte (number);
            go (songNumber);
            return { true, false };
        case erasePattern:
            if (number < numPatterns)
                m.erase (number);
            m.pattern = byte (number);
            go (patternNumber);
            return { true, false };

        case copySong:
            if (! m.appendSong (m.song, number))
                return {};
            m.song = byte (number);
            go (songNumber);
            return { true, false };
        case copyPattern:
            if (! m.append (m.pattern, number))
                return {};
            m.pattern = byte (number);
            go (patternNumber);
            return { true, false };

        case timeSignature: case numMeasures: // only while the pattern is empty
            if (number == 0 || ! m.isEmpty (m.pattern) || m.pattern >= numPatterns)
                return {};
            (now == timeSignature ? m.patterns[m.pattern].beats : m.patterns[m.pattern].measures) = byte (number);
            m.patterns[m.pattern].measure();
            return { true, false };

        case buildPattern:
            pending = put (Step::ofPattern (number), m);
            return { pending, false };
        default: return {};
    }
}

// The arrows: one more or one less of whatever is chosen.
DrumtraksComposer::Answer DrumtraksComposer::step (int by, Memory& m, bool running) noexcept
{
    typed = -1;
    const bool hasPattern = m.pattern < numPatterns;
    const auto turn = [by] (std::uint8_t& value, int count)
    {
        const int to = std::clamp (value + by, 0, count - 1);
        const bool moves = to != value;
        value = byte (to);
        return Answer { moves, false };
    };
    switch (now)
    {
        case songNumber:    m.song = byte (round100 (m.song + by)); return { true, false };
        case patternNumber: m.pattern = byte (round100 (m.pattern + by)); return { true, false };
        case buildPattern:
            place = std::clamp (place + by, 0, (int) m.songAt (m.song).count);
            pending = false;
            return {};
        case buildVolume: change = std::clamp (change + by, -15, 15); return {};
        case buildTempo:
            if (place > 0)
                change = std::clamp (change + by, -15, 15);
            return {};
        case errorCorrect: return hasPattern ? turn (m.patterns[m.pattern].correction, numCorrections) : Answer {};
        case swingPercent:
            return hasPattern && ! running && m.patterns[m.pattern].canSwing() ? turn (m.patterns[m.pattern].swing, numSwings) : Answer {};
        case timeSignature: case numMeasures:
        {
            if (! hasPattern || ! m.isEmpty (m.pattern))
                return {};
            auto& p = m.patterns[m.pattern];
            Answer a;
            if (now == timeSignature)
                a = turn (p.beatValue, numBeatValues);
            else
            {
                const int to = std::clamp (p.measures + by, 1, 99);
                a.changed = to != p.measures;
                p.measures = byte (to);
            }
            p.measure();
            return a;
        }
        default: return {};
    }
}

// Writes a step where the song is being built; one put at its end makes it longer.
bool DrumtraksComposer::put (Step s, Memory& m) noexcept
{
    if (m.song >= numSongs)
        return false;
    auto& song = m.songs[m.song];
    if (place >= song.count)
    {
        if (song.count >= maxSteps || m.isFull())
            return false;
        place = song.count++;
    }
    song.steps[(size_t) place] = s;
    return true;
}

DrumtraksComposer::Answer DrumtraksComposer::enter (Memory& m) noexcept
{
    if (m.song >= numSongs)
        return {};
    auto& song = m.songs[m.song];
    Answer a;
    switch (now)
    {
        case buildSong:
            go (buildPattern);
            place = 0;
            break;
        case buildPattern:
            if (typed < 0 && pending)
            {
                pending = false;
                ++place;
            }
            else
                go (songNumber);
            break;
        case buildVolume: case buildTempo:
            if (now == buildVolume || place > 0)
            {
                a.changed = put (Step::ofChange (now == buildVolume ? Step::Kind::volume : Step::Kind::tempo, change), m);
                place += a.changed ? 1 : 0;
            }
            go (buildPattern);
            break;
        case insertStep:
            if (song.count < maxSteps && ! m.isFull())
            {
                std::copy_backward (song.steps.begin() + place, song.steps.begin() + song.count, song.steps.begin() + song.count + 1);
                song.steps[(size_t) place] = {};
                ++song.count;
                a.changed = true;
            }
            go (buildPattern);
            break;
        case deleteStep:
            if (place < song.count)
            {
                std::copy (song.steps.begin() + place + 1, song.steps.begin() + song.count, song.steps.begin() + place);
                --song.count;
                a.changed = true;
            }
            go (buildPattern);
            break;
        default: break;
    }
    return a;
}

Display4 DrumtraksComposer::display (const Memory& m, const DrumtraksPlayer& player, bool running, int beatsPerMinute) const noexcept
{
    Display4 d { ' ', ' ', ' ', ' ' };
    const auto writeTempo = [&d] (int bpm)
    {
        d[0] = 'T';
        d[1] = bpm >= 100 || bpm == 0 ? (char) ('0' + bpm / 100) : ' ';
        writeNumber (d, 2, bpm % 100);
    };
    if (showsTempo)
    {
        writeTempo (beatsPerMinute);
        return d;
    }
    const auto& p = m.patternAt (m.pattern);
    const auto& song = m.songAt (m.song);
    switch (now)
    {
        case songNumber: case buildSong:
            if (running && now == songNumber)
            {
                writeNumber (d, 0, player.step());
                if (player.pattern() >= 0)
                    writeNumber (d, 2, player.pattern());
            }
            else
                writeNumber (d, 0, m.song);
            break;
        case eraseSong: case copySong: case erasePattern: case copyPattern: break; // waits for a number

        case buildPattern: case insertStep: case deleteStep:
            writeNumber (d, 0, place);
            if (place >= song.count)
                d[3] = 'E';
            else if (const auto s = song.steps[(size_t) place]; s.kind() == Step::Kind::pattern)
                writeNumber (d, 2, s.pattern());
            else if (s.kind() != Step::Kind::blank)
                d[2] = s.kind() == Step::Kind::volume ? 'U' : 'T';
            break;
        case buildTempo:
            if (place == 0)
            {
                writeTempo (song.initialTempo == 0 ? 0 : tempos[song.initialTempo - 1]);
                break;
            }
            [[fallthrough]];
        case buildVolume:
            writeWord (d, 0, now == buildVolume ? 'U' : 'T', change < 0 ? '[' : ']');
            writeNumber (d, 2, change < 0 ? -change : change);
            break;

        case patternNumber: case recordMode: writeNumber (d, 2, m.pattern); break;
        case eraseInstrument:                writeWord (d, 2, 'E', 'r'); break;
        case errorCorrect:
            writeWord (d, 0, '1', '-');
            writeNumber (d, 2, corrections[p.correction]);
            break;
        case swingPercent: writeNumber (d, 2, swings[p.swing]); break;
        case timeSignature:
            writeNumber (d, 0, p.beats);
            writeNumber (d, 2, beatValues[p.beatValue]);
            break;
        case numMeasures: writeNumber (d, 2, p.measures); break;
        default: break;
    }
    if (typed >= 0) // half a number
    {
        const int at = now == songNumber || now == eraseSong || now == copySong || now == timeSignature ? 0 : 2;
        writeWord (d, at, (char) ('0' + typed), ' ');
        if (now == songNumber)
            d[2] = d[3] = ' ';
    }
    if (showsMemory)
        writeNumber (d, 0, m.percentLeft());
    return d;
}
} // namespace omega::drumtraks
