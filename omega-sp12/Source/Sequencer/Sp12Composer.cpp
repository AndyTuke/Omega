#include "Sequencer/Sp12Composer.h"

#include <cmath>
#include <cstring>

namespace omega::sp12
{
namespace
{
constexpr int hiResStep = 4; // step programming goes through HiRes by sixty-fourth triplets
constexpr int firstSpecial = 11;
constexpr const char* specialNames[] = { "Catalog", "Clear All", "Memory Left", "Write SMPTE", "Clear Sounds", "Clear Sequences", "Copy Sound", "Swap Sounds", "Default Decay", "Dk/Tune Range" };
constexpr int numSpecials = 10;
constexpr const char* gainNames[] = { "+00dB", "+20dB", "+40dB" };
constexpr const char* rangeNames[] = { "Normal", "Lower, Shorter", "Higher, Longer" };

int stepTicks (const Memory& m) noexcept { return m.correction == hiRes ? hiResStep : corrections[m.correction]; }
int rounded (float v) noexcept { return (int) std::lround (v); }
// How far along a line of sixteen a level is, over 48 dB.
int columnsOf (float level) noexcept { return std::clamp ((int) std::ceil (16.0f + 16.0f * 20.0f * std::log10 (std::max (level, 1.0e-6f)) / 48.0f), 0, 16); }

// Writes on the display from a place on.
struct Pen
{
    Lcd& lcd;
    int at;
    Pen& operator<< (const char* s) noexcept
    {
        for (; *s != 0; ++s)
            *this << *s;
        return *this;
    }
    Pen& operator<< (char c) noexcept
    {
        if (at < 32)
            lcd.text[(std::size_t) at++] = c;
        return *this;
    }
    Pen& number (int v, int digits) noexcept
    {
        int scale = 1;
        for (int i = 1; i < digits; ++i)
            scale *= 10;
        for (; scale > 0; scale /= 10)
            *this << (char) ('0' + v / scale % 10);
        return *this;
    }
    Pen& tempo (int tenths) noexcept { return (*this << (char) Lcd::note << '=').number (tenths / 10, 3) << '.' << (char) ('0' + tenths % 10); }
    Pen& seconds (int values) noexcept // of sound, in hundredths
    {
        const int hundredths = (int) (((std::int64_t) values * 100 + 13021) / 26042);
        return (number (hundredths / 100, 1) << '.').number (hundredths % 100, 2) << 's';
    }
};
} // namespace

// ---- Small things

void Sp12Composer::ask (Screen s, int value, int low, int high, int digits) noexcept
{
    screen = s;
    field = { std::clamp (value, low, high), low, high, digits };
}

Sp12Composer::Answer Sp12Composer::say (const char* top, const char* bottom, Screen next) noexcept
{
    screen = Screen::message;
    after = next;
    topText = top;
    bottomText = bottom;
    return {};
}

bool Sp12Composer::type (int d, Answer& a) noexcept
{
    if (field.digits == 0)
    {
        a.beep = true;
        return false;
    }
    field.entry = field.typed == 0 ? d : field.entry * 10 + d;
    if (++field.typed < field.digits)
        return false;
    field.typed = 0;
    if (field.entry < field.low || field.entry > field.high)
    {
        a.beep = true;
        return false;
    }
    field.value = field.entry;
    return true;
}

Sp12Composer::Screen Sp12Composer::menu() const noexcept
{
    return module == setUp ? Screen::setUpMenu : module == disk ? Screen::diskMenu : module == sync ? Screen::syncMenu : module == sample ? Screen::meter : Screen::home;
}

bool Sp12Composer::isQuestion() const noexcept
{
    switch (screen)
    {
        case Screen::copySure: case Screen::eraseSegmentSure: case Screen::eraseSoundSure: case Screen::endSure: case Screen::exitMulti: case Screen::dynamics: case Screen::cutKeep:
        case Screen::removeSure: case Screen::pitchKeys: case Screen::clearSure: case Screen::copySoundSure: case Screen::swapSoundSure: case Screen::sampleOver:
            return true;
        default: return false;
    }
}

bool Sp12Composer::hasOpenRepeat (const Song& s, int before) noexcept
{
    bool open = false;
    for (int i = 0; i < before; ++i)
        open = s.steps[(std::size_t) i].kind == Step::repeat || (open && s.steps[(std::size_t) i].kind != Step::endRepeat);
    return open;
}

int Sp12Composer::nextEmptyUser (const Library& l) const noexcept
{
    for (int u = 0; u < keysInBank; ++u)
        if (! l.isOwn (user1 + u))
            return u;
    return target;
}

int Sp12Composer::sampleValues (const Library& l) const noexcept { return std::min (l.longestFor (sampleInto()), sampleTenths * 26042 / 10 + 4); }

void Sp12Composer::started() noexcept
{
    if (screen != Screen::tempo && screen != Screen::correct && module == none && ! isMeasuring())
        screen = Screen::home;
}

void Sp12Composer::showFor (const Desk& d) noexcept
{
    goHome();
    edits = false;
    place = std::min<int> (d.memory.currentSong().first > 0 ? d.memory.currentSong().first - 1 : 0, d.memory.currentSong().count);
}

// ---- Keys

Sp12Composer::Answer Sp12Composer::press (Key key, Desk& d) noexcept
{
    if (key == keySelect)
    {
        shownBank = (shownBank + 1) % numBanks;
        return {};
    }
    if (key == keyPerform)
    {
        tunes = ! tunes;
        return {};
    }
    if (screen == Screen::message || screen == Screen::graph) // it has been read
    {
        const bool graphOver = screen == Screen::graph;
        screen = after;
        if (key == keyEnter || (! graphOver && key <= keyMore))
            return {};
    }
    switch (key)
    {
        case keySetUp:  return toModule (setUp, d);
        case keyDisk:   return toModule (disk, d);
        case keySync:   return toModule (sync, d);
        case keySample: return toModule (sample, d);
        default: break;
    }
    if (isQuestion() && (key == keyNo || key == keyYes))
        return yesNo (key == keyYes, d);
    if (key <= keyYes)
        return screen == Screen::home ? home (key, d) : digit (key, d);
    if (key == keyLess || key == keyMore)
        return arrow (key == keyMore ? 1 : -1, d);
    if (key == keyEnter)
        return enter (d);
    if (module != none) // an active module has the front to itself
        return Answer::no();
    if (key == keyTempo && d.followsSong)
        return say ("The song in your", "DAW sets it", Screen::home);
    if (key == keyTempo)
    {
        ask (Screen::tempo, d.tempo, slowest, fastest, 4);
        return {};
    }
    if (key == keyMode)
    {
        if (d.recording)
            return Answer::no();
        goHome();
        edits = false;
        d.memory.playsSong ^= 1;
        showFor (d);
        auto a = Answer::ofMemory();
        a.again = true;
        return a;
    }
    return d.memory.playsSong != 0 ? songKey (key, d) : segmentKey (key, d);
}

bool Sp12Composer::record (Desk& d) noexcept
{
    if (d.memory.playsSong == 0)
        return false;
    edits = ! edits;
    if (module == none)
        screen = Screen::home;
    field = {};
    return true;
}

// The display at rest: two digits choose a segment or a song, or write a segment into the song.
Sp12Composer::Answer Sp12Composer::home (Key key, Desk& d) noexcept
{
    field.low = 0;
    field.high = 99;
    field.digits = 2;
    Answer a;
    if (! type (key, a))
        return a;
    a.memory = true;
    if (d.memory.playsSong == 0)
        d.memory.segment = (std::uint8_t) field.value;
    else if (edits)
        return put ({ Step::segment, (std::int8_t) field.value }, d);
    else
    {
        d.memory.song = (std::uint8_t) field.value;
        place = 0;
        a.again = true;
    }
    return a;
}

Sp12Composer::Answer Sp12Composer::put (Step s, Desk& d) noexcept
{
    auto& song = d.memory.currentSong();
    song.steps[(std::size_t) place] = s;
    song.count = std::max (song.count, (std::uint8_t) (place + 1));
    return Answer::ofMemory();
}

Sp12Composer::Answer Sp12Composer::next (Desk& d) noexcept
{
    screen = Screen::home;
    field = {};
    place = std::min ({ place + 1, (int) d.memory.currentSong().count, maxSteps - 1 });
    return {};
}

Sp12Composer::Answer Sp12Composer::songKey (Key key, Desk& d) noexcept
{
    auto& song = d.memory.currentSong();
    if (screen == Screen::end && (key == keyEnd || key == keyRepeat)) // END, and then how
    {
        screen = Screen::home;
        if (key == keyRepeat)
            return put ({ Step::loop }, d);
        if (place > 0)
            return put ({ Step::end }, d);
        screen = Screen::endSure;
        return {};
    }
    if (! edits)
        return Answer::no();
    screen = Screen::home;
    field = {};
    switch (key)
    {
        case keyTrigger:
            ask (Screen::trigger, numClicks - 1, 0, numClicks - 1, 0);
            return live (d);
        case keyRepeat:
            if (! hasOpenRepeat (song, place))
                return put ({ Step::repeat }, d);
            ask (Screen::repeats, 2, 1, 99, 2);
            return live (d);
        case keySubSong:
            ask (Screen::subSong, 0, 0, 99, 2);
            return live (d);
        case keyEnd:
            ask (Screen::end, 0, 0, 99, 2);
            return {};
        case keyInsert:
            if (place >= song.count || song.count >= maxSteps)
                return Answer::no();
            std::copy_backward (song.steps.begin() + place, song.steps.begin() + song.count, song.steps.begin() + song.count + 1);
            song.steps[(std::size_t) place] = {};
            ++song.count;
            return Answer::ofMemory();
        case keyDelete:
            if (place >= song.count)
                return Answer::no();
            std::copy (song.steps.begin() + place + 1, song.steps.begin() + song.count, song.steps.begin() + place);
            song.steps[(std::size_t) --song.count] = {};
            return Answer::ofMemory();
        case keyTempoChange:
            ask (Screen::changeKind, 1, 1, 2, 1);
            return {};
        case keyMixChange:
            ask (Screen::mixStep, 1, 1, numMixes, 1);
            return live (d);
        default: return Answer::no();
    }
}

Sp12Composer::Answer Sp12Composer::segmentKey (Key key, Desk& d) noexcept
{
    auto& m = d.memory;
    if (key == keyErase && (isStepping() || (d.running && d.recording))) // held on the original: the play keys erase
    {
        erases = ! erases;
        return {};
    }
    if (key == keyStep && isStepping())
    {
        goHome();
        return {};
    }
    if (key == keyCorrect)
    {
        ask (Screen::correct, m.correction, 0, numCorrections - 1, 0);
        return {};
    }
    if (d.running)
        return Answer::no();
    goHome();
    switch (key)
    {
        case keyMetronome: ask (Screen::metronome, m.metronome, 0, numClicks - 1, 0); return {};
        case keySwing:     ask (Screen::swing, m.current().swing, 0, numSwings - 1, 0); return {};
        case keyCopy:      ask (Screen::copyFrom, m.segment, 0, 99, 2); return {};
        case keySignature:
        case keyLength:
            if (m.current().count > 0)
                return say ("Segment already", "recorded", Screen::home);
            if (key == keySignature)
                ask (Screen::beats, m.current().beats, 1, 99, 2);
            else
                ask (Screen::lengthBars, m.current().bars, 0, 99, 2);
            counted = -1;
            return {};
        case keyErase:     ask (Screen::erase, m.segment, 0, 99, 2); return {};
        case keyStep:
            screen = Screen::stepProgram;
            stepAt = 0;
            m.current().recorded = 1;
            return Answer::ofMemory();
        default: return Answer::no();
    }
}

// ---- Numbers

Sp12Composer::Answer Sp12Composer::digit (int n, Desk& d) noexcept
{
    Answer a;
    if (! type (n, a))
        return a;
    switch (screen)
    {
        case Screen::setUpMenu:  return setUpFunction (field.value, d);
        case Screen::special:    return specialFunction (field.value, d);
        case Screen::diskOrTape: ask (Screen::diskMenu, 1, 0, 9, 1); return {};
        case Screen::diskMenu:   return diskFunction (field.value, d);
        case Screen::meter:
        case Screen::sampling:   return sampleFunction (field.value, d);
        case Screen::erase:
            first = field.value;
            screen = Screen::eraseSegmentSure;
            return {};
        case Screen::end: screen = Screen::home; return put ({ Step::link, (std::int8_t) field.value }, d);
        case Screen::removeWhich: return pick (user1 + field.value - 1, d);
        case Screen::syncMenu:
            screen = Screen::syncChoice;
            return {};
        default: return live (d);
    }
}

Sp12Composer::Answer Sp12Composer::arrow (int by, Desk& d) noexcept
{
    auto& m = d.memory;
    if (screen == Screen::home)
    {
        field.typed = 0;
        if (m.playsSong != 0)
        {
            place = std::clamp (place + by, 0, std::min<int> (m.currentSong().count, maxSteps - 1));
            return {};
        }
        m.segment = (std::uint8_t) std::clamp (m.segment + by, 0, numSegments - 1);
        return Answer::ofMemory();
    }
    if (screen == Screen::stepProgram)
    {
        const int step = stepTicks (m), all = (int) m.current().ticks, steps = (all + step - 1) / step;
        stepAt = (std::uint32_t) ((((int) stepAt + (by > 0 ? 0 : step - 1)) / step + by + steps) % steps * step);
        return {};
    }
    if (screen == Screen::special || screen == Screen::diskList)
    {
        browsed = std::clamp (browsed + by, 0, screen == Screen::special ? numSpecials - 1 : numSounds - 1);
        return {};
    }
    if (isQuestion() || field.high <= field.low)
        return Answer::no();
    field.typed = 0;
    field.value = std::clamp (field.value + by * (screen == Screen::tempo ? 10 : 1), field.low, field.high);
    return live (d);
}

// What changes as the number does, before ENTER.
Sp12Composer::Answer Sp12Composer::live (Desk& d) noexcept
{
    auto& m = d.memory;
    const int v = field.value;
    switch (screen)
    {
        case Screen::tempo:     return Answer::ofTempo (v);
        case Screen::correct:   m.correction = (std::uint8_t) v; return Answer::ofMemory();
        case Screen::metronome: m.metronome = (std::uint8_t) v; return Answer::ofMemory();
        case Screen::swing:     m.current().swing = (std::uint8_t) v; return Answer::ofMemory();
        case Screen::beats: case Screen::beatValue: case Screen::lengthBars: case Screen::lengthBeats:
        {
            auto& s = m.current();
            counted = -1;
            (screen == Screen::beats ? s.beats : screen == Screen::beatValue ? s.beatValue : screen == Screen::lengthBars ? s.bars : s.extraBeats) = (std::uint8_t) v;
            s.measure();
            return Answer::ofMemory();
        }
        case Screen::trigger:    return put ({ Step::trigger, (std::int8_t) v }, d);
        case Screen::repeats:    return put ({ Step::endRepeat, (std::int8_t) v }, d);
        case Screen::subSong:    return put ({ Step::subSong, (std::int8_t) v }, d);
        case Screen::mixStep:    return put ({ Step::mix, (std::int8_t) (v - 1) }, d);
        case Screen::changeKind:
            first = v;
            second = 0;
            ask (Screen::changeBy, 0, 0, 99, 2);
            return put ({ Step::tempo, 0 }, d);
        case Screen::changeBy:   second = v; return put ({ Step::tempo, (std::int8_t) (first == 1 ? v : -v) }, d);
        case Screen::changeOver: return put ({ Step::tempo, (std::int8_t) (first == 1 ? second : -second), (std::uint8_t) v }, d);
        case Screen::channel:    d.kit.now[(std::size_t) first].setOutput (v - 1); return Answer::ofKit();
        case Screen::decayTune:  d.kit.now[(std::size_t) first].setUsesDecay (v == 1); return Answer::ofKit();
        case Screen::range:      d.kit.ranges[(std::size_t) first] = (std::uint8_t) v; return Answer::ofKit();
        case Screen::defaultDecay: d.kit.defaultDecay = (std::uint8_t) v; return Answer::ofKit();
        case Screen::gain:       d.kit.gainStep = (std::uint8_t) v; return Answer::ofKit();
        case Screen::threshold:  d.kit.threshold = (std::uint8_t) v; return Answer::ofKit();
        case Screen::midiChannel: d.kit.midiChannel = (std::uint8_t) (v - 1); return Answer::ofKit();
        case Screen::midiMode:   d.kit.omni = v == 1 ? 1 : 0; return Answer::ofKit();
        case Screen::sampleChannel: d.kit.now[(std::size_t) sampleInto()].setOutput (v - 1); return Answer::ofKit();
        case Screen::sampleLength:  sampleTenths = v; return {};
        default: return {}; // it waits for ENTER
    }
}

Sp12Composer::Answer Sp12Composer::enter (Desk& d) noexcept
{
    auto& m = d.memory;
    if (field.typed > 0) // half a number: back to what it was
    {
        field.typed = 0;
        return {};
    }
    const int v = field.value;
    switch (screen)
    {
        case Screen::special: return browsed > 0 ? specialFunction (firstSpecial + browsed, d) : Answer {}; // the one it shows
        case Screen::home: return m.playsSong != 0 && edits ? next (d) : Answer {};
        case Screen::trigger: case Screen::repeats: case Screen::subSong: case Screen::mixStep: case Screen::changeOver: return next (d);
        case Screen::changeBy: ask (Screen::changeOver, 0, 0, 32, 2); return {};
        case Screen::beats:      ask (Screen::beatValue, m.current().beatValue, 0, numBeatValues - 1, 0); return {};
        case Screen::lengthBars: ask (Screen::lengthBeats, m.current().extraBeats, 0, 99, 2); return {};
        case Screen::copyFrom:
            if (m.segments[(std::size_t) v].count == 0)
                return say ("Segment Empty", "", Screen::home);
            first = v;
            ask (Screen::copyTo, v, 0, 99, 2);
            return {};
        case Screen::copyTo:
            second = v;
            if (second == first)
            {
                ask (Screen::copyTimes, 2, 1, 99, 2);
                return {};
            }
            screen = Screen::copySure;
            return m.segments[(std::size_t) second].count > 0 ? Answer {} : yesNo (true, d);
        case Screen::copyTimes:
            goHome();
            if (v > 1 && ! m.repeat (first, v))
                return say ("Too long, or", "memory full", Screen::home);
            return Answer::ofMemory();
        case Screen::defineMix:
            d.kit.mixes[(std::size_t) (v - 1)] = d.kit.now;
            screen = Screen::setUpMenu;
            ask (Screen::setUpMenu, 11, 11, 23, 2);
            return Answer::ofKit();
        case Screen::selectMix:
            d.kit.now = d.kit.mixes[(std::size_t) (v - 1)];
            ask (Screen::setUpMenu, 11, 11, 23, 2);
            return Answer::ofKit();
        case Screen::cutWhich: return pick (user1 + v - 1, d);
        case Screen::cut: screen = Screen::cutKeep; return {};
        case Screen::firstStep:
            m.currentSong().first = (std::uint8_t) (v - 1);
            ask (Screen::setUpMenu, 11, 11, 23, 2);
            return Answer::ofMemory();
        case Screen::midiChannel: ask (Screen::midiMode, d.kit.omni != 0 ? 1 : 2, 1, 2, 1); return {};
        case Screen::midiMode:    screen = Screen::pitchKeys; return {};
        case Screen::left: case Screen::defaultDecay: case Screen::range: case Screen::copySound: case Screen::copySoundTo: case Screen::swapSound: case Screen::swapSoundTo:
            ask (Screen::special, firstSpecial, firstSpecial, firstSpecial + numSpecials - 1, 2);
            return {};
        case Screen::channel: case Screen::decayTune: case Screen::multi: case Screen::removeWhich:
            ask (Screen::setUpMenu, 11, 11, 23, 2);
            return {};
        case Screen::diskSound: case Screen::diskList: ask (Screen::diskMenu, 1, 0, 9, 1); return {};
        case Screen::syncChoice:
        {
            auto a = Answer::ofKit();
            ask (Screen::syncMenu, v, 1, 4, 1);
            if (v == 4)
                return say ("No click input", "on this one", Screen::syncMenu);
            d.kit.followsMidi = v == 2 ? 1 : 0;
            a.order.kind = v == 3 ? Order::followSong : Order::useOwnClock;
            return a;
        }
        case Screen::sampleUser:
            target = v - 1;
            sampleTenths = std::min (25, d.library.longestFor (sampleInto()) * 10 / 26042);
            if (d.library.isOwn (sampleInto()))
            {
                screen = Screen::sampleOver;
                return {};
            }
            ask (Screen::sampleChannel, d.kit.now[(std::size_t) sampleInto()].output() + 1, 1, 8, 1);
            return {};
        case Screen::sampleChannel: case Screen::gain: case Screen::threshold: case Screen::sampleLength: case Screen::sampling:
        {
            const bool over = screen == Screen::sampling;
            ask (Screen::meter, 1, 1, 9, 1);
            Answer a;
            a.sampling = over ? Sampling::stop : Sampling::nothing;
            return a;
        }
        default:
            if (module != none)
                return {};
            goHome();
            return {};
    }
}

Sp12Composer::Answer Sp12Composer::yesNo (bool yes, Desk& d) noexcept
{
    auto& m = d.memory;
    Answer a;
    const auto toSetUp = [this] { ask (Screen::setUpMenu, 11, 11, 23, 2); };
    const auto toSpecial = [this] { ask (Screen::special, firstSpecial, firstSpecial, firstSpecial + numSpecials - 1, 2); };
    switch (screen)
    {
        case Screen::copySure:
            goHome();
            if (yes && ! m.copy (first, second))
                return say ("Memory Full", "", Screen::home);
            a.memory = yes;
            break;
        case Screen::eraseSegmentSure:
        case Screen::eraseSoundSure:
            if (! yes)
                ask (Screen::erase, m.segment, 0, 99, 2);
            else if (screen == Screen::eraseSegmentSure)
                m.erase (first);
            else
                m.remove (m.segment, [this] (const Hit& h) { return h.sound == first; });
            if (yes)
                goHome();
            a.memory = yes;
            break;
        case Screen::endSure:
            screen = Screen::home;
            if (yes)
            {
                auto& s = m.currentSong();
                s = {};
                a.memory = true;
            }
            break;
        case Screen::exitMulti:
            if (yes)
                d.kit.multis[(std::size_t) shownBank].kind = Multi::off;
            a.kit = yes;
            toSetUp();
            break;
        case Screen::dynamics:
            d.kit.dynamicKeys = yes ? 1 : 0;
            a.kit = true;
            toSetUp();
            break;
        case Screen::pitchKeys:
            d.kit.pitchKeys = yes ? 1 : 0;
            a.kit = true;
            toSetUp();
            break;
        case Screen::cutKeep:
            if (const auto& c = d.kit.cuts[(std::size_t) first]; yes && c.end > c.start)
                a.order = { Order::trim, (std::uint8_t) first, 0, c.start, c.end };
            toSetUp();
            break;
        case Screen::removeSure:
            if (yes)
            {
                a.order = { Order::remove, (std::uint8_t) first };
                d.kit.cuts[(std::size_t) first] = {};
                a.kit = true;
            }
            toSetUp();
            break;
        case Screen::clearSure:
            if (yes && first != 15)
            {
                const auto was = m;
                m = {};
                m.playsSong = was.playsSong;
                a.memory = a.again = true;
            }
            if (yes && first != 16)
            {
                a.order.kind = Order::clear;
                d.kit.cuts = {};
                a.kit = true;
            }
            toSpecial();
            break;
        case Screen::copySoundSure:
            if (yes)
            {
                a.order = { Order::copy, (std::uint8_t) first, (std::uint8_t) second };
                d.kit.ranges[(std::size_t) second] = d.kit.ranges[(std::size_t) first];
                d.kit.cuts[(std::size_t) second] = d.kit.cuts[(std::size_t) first];
                a.kit = true;
            }
            toSpecial();
            break;
        case Screen::swapSoundSure:
            if (yes)
            {
                // Every hit of the one in this segment is the other's from now on, with its pitch and level.
                const int start = m.firstHit (m.segment);
                for (int i = 0; i < m.current().count; ++i)
                    if (auto& h = m.hits[(std::size_t) (start + i)]; h.sound == first)
                        h.sound = (std::uint8_t) second;
                a.memory = true;
            }
            toSpecial();
            break;
        case Screen::sampleOver:
            if (yes)
                ask (Screen::sampleChannel, d.kit.now[(std::size_t) sampleInto()].output() + 1, 1, 8, 1);
            else
                ask (Screen::sampleUser, target + 1, 1, 8, 1);
            break;
        default: break;
    }
    return a;
}

// ---- The modules

Sp12Composer::Answer Sp12Composer::toModule (Module m, Desk& d) noexcept
{
    Answer a;
    if (module == sample)
        a.sampling = Sampling::stop;
    if (module == m || (isStepping() && m != none))
    {
        goHome();
        return a;
    }
    if (d.recording && m != setUp)
        return Answer::no();
    goHome();
    module = m;
    switch (m)
    {
        case setUp: ask (Screen::setUpMenu, 11, 11, 23, 2); break;
        case disk:  ask (Screen::diskOrTape, 2, 1, 2, 1); break;
        case sync:  ask (Screen::syncMenu, d.followsSong ? 3 : d.kit.followsMidi != 0 ? 2 : 1, 1, 4, 1); break;
        case sample:
            target = nextEmptyUser (d.library);
            sampleTenths = std::min (25, d.library.longestFor (sampleInto()) * 10 / 26042);
            ask (Screen::meter, 1, 1, 9, 1);
            break;
        default: break;
    }
    return a;
}

Sp12Composer::Answer Sp12Composer::setUpFunction (int f, Desk& d) noexcept
{
    switch (f)
    {
        case 11: case 12: first = f == 11 ? Multi::pitch : Multi::level; screen = Screen::multi; field = {}; return {};
        case 13: screen = Screen::exitMulti; return {};
        case 14: screen = Screen::dynamics; return {};
        case 15: ask (Screen::defineMix, 1, 1, numMixes, 1); return {};
        case 16: ask (Screen::selectMix, 1, 1, numMixes, 1); return {};
        case 17: case 18:
            screen = f == 17 ? Screen::channel : Screen::decayTune;
            field = {};
            return lastPicked >= 0 ? pick (lastPicked, d) : Answer {};
        case 19: ask (Screen::cutWhich, target + 1, 1, 8, 1); return {};
        case 20: ask (Screen::removeWhich, 1, 1, 8, 1); return {};
        case 21: ask (Screen::firstStep, d.memory.currentSong().first + 1, 1, maxSteps, 2); return {};
        case 22: ask (Screen::midiChannel, d.kit.midiChannel + 1, 1, 16, 2); return {};
        default:
            browsed = 0;
            ask (Screen::special, firstSpecial, firstSpecial, firstSpecial + numSpecials - 1, 2);
            return {};
    }
}

Sp12Composer::Answer Sp12Composer::specialFunction (int f, Desk& d) noexcept
{
    switch (f)
    {
        case 11: browsed = 0; return {};
        case 12: case 15: case 16: first = f; screen = Screen::clearSure; return {};
        case 13: screen = Screen::left; return {};
        case 14: return say ("No tape output", "on this one", Screen::special);
        case 17: screen = Screen::copySound; field = {}; return {};
        case 18: screen = Screen::swapSound; field = {}; return {};
        case 19: ask (Screen::defaultDecay, d.kit.defaultDecay, 0, 31, 0); return {};
        case 20:
            first = lastPicked >= 0 && d.library.isOwn (lastPicked) ? lastPicked : (int) user1;
            ask (Screen::range, d.kit.ranges[(std::size_t) first], 0, 2, 0);
            return {};
        default: return Answer::no();
    }
}

Sp12Composer::Answer Sp12Composer::diskFunction (int f, Desk&) noexcept
{
    switch (f)
    {
        case 1: case 2: return say ("Saved with your", "project", Screen::diskMenu);
        case 3: case 4: case 5: return say ("They come with", "your project", Screen::diskMenu);
        case 6: screen = Screen::diskSound; field = {}; return {};
        case 7: case 8: return say ("All is well", "", Screen::diskMenu);
        case 9: screen = Screen::diskList; browsed = 0; return {};
        default: return say ("No disk to", "format", Screen::diskMenu);
    }
}

Sp12Composer::Answer Sp12Composer::sampleFunction (int f, Desk& d) noexcept
{
    Answer a;
    a.sampling = screen == Screen::sampling ? Sampling::stop : Sampling::nothing;
    ask (Screen::meter, 1, 1, 9, 1);
    switch (f)
    {
        case 2: ask (Screen::sampleUser, target + 1, 1, 8, 1); break;
        case 3: ask (Screen::gain, d.kit.gainStep, 0, 2, 0); break;
        case 4: ask (Screen::threshold, d.kit.threshold, 0, 15, 0); break;
        case 5: ask (Screen::sampleLength, sampleTenths, 1, std::clamp (d.library.longestFor (sampleInto()) * 10 / 26042, 1, 25), 0); break;
        case 6: case 7: case 9:
            if (! d.hasInput)
                return say ("No audio input:", "use sound files", Screen::meter);
            if (sampleValues (d.library) < 100)
                return say ("Memory Full", "", Screen::meter);
            screen = Screen::sampling;
            a.sampling = f == 9 ? Sampling::force : Sampling::arm;
            break;
        default: break;
    }
    return a;
}

// ---- The play keys and the sliders

Sp12Composer::Answer Sp12Composer::pick (int sound, Desk& d) noexcept
{
    lastPicked = sound;
    auto& kit = d.kit;
    const auto& place_ = kit.now[(std::size_t) sound];
    switch (screen)
    {
        case Screen::multi:
            kit.multis[(std::size_t) shownBank].begin ((Multi::Kind) first, sound, place_);
            tunes = first == Multi::pitch;
            after = Screen::setUpMenu;
            ask (Screen::graph, 0, 0, 0, 0);
            field = { 11, 11, 23, 2 };
            return Answer::ofKit();
        case Screen::channel:   first = sound; ask (Screen::channel, place_.output() + 1, 1, 8, 1); return {};
        case Screen::decayTune: first = sound; ask (Screen::decayTune, place_.usesDecay() ? 1 : 2, 1, 2, 1); return {};
        case Screen::range:     first = sound; ask (Screen::range, kit.ranges[(std::size_t) sound], 0, 2, 0); return {};
        case Screen::erase:     first = sound; screen = Screen::eraseSoundSure; return {};
        case Screen::removeWhich:
            if (! d.library.isOwn (sound))
                return Answer::no();
            first = sound;
            screen = Screen::removeSure;
            return {};
        case Screen::cutWhich:
            if (! d.library.isOwn (sound))
                return Answer::no();
            first = sound;
            cutSliders = { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
            if (auto& c = kit.cuts[(std::size_t) sound]; c.end == 0 || (int) c.end > d.library.lengths[(std::size_t) sound])
                c = { 0, (std::uint32_t) d.library.lengths[(std::size_t) sound], 0 };
            screen = Screen::cut;
            return Answer::ofKit();
        case Screen::copySound:   first = sound; screen = Screen::copySoundTo; return {};
        case Screen::copySoundTo: second = sound; screen = Screen::copySoundSure; return {};
        case Screen::swapSound:   first = sound; screen = Screen::swapSoundTo; return {};
        case Screen::swapSoundTo: second = sound; screen = Screen::swapSoundSure; return {};
        case Screen::diskSound:
        {
            Answer a;
            a.order = { Order::openFile, (std::uint8_t) sound };
            return a;
        }
        default: return {};
    }
}

Sp12Composer::Answer Sp12Composer::slide (int i, float v, Desk& d) noexcept
{
    auto& kit = d.kit;
    const auto set = [&] (int value)
    {
        field.typed = 0;
        field.value = std::clamp (value, field.low, field.high);
        return live (d);
    };
    if (i == 0)
        switch (screen)
        {
            case Screen::tempo:        return set (slowest + rounded (v * 200.0f) * 10);
            case Screen::threshold:
            case Screen::sampleLength:
            case Screen::defaultDecay: return set (field.low + rounded (v * (float) (field.high - field.low)));
            case Screen::special:      browsed = rounded (v * (float) (numSpecials - 1)); return {};
            case Screen::diskList:     browsed = rounded (v * (float) (numSounds - 1)); return {};
            default: break;
        }
    if (screen == Screen::cut)
    {
        if (i >= (int) cutSliders.size())
            return {};
        cutSliders[(std::size_t) i] = v;
        const auto& s = cutSliders;
        auto& c = kit.cuts[(std::size_t) first];
        const int all = d.library.lengths[(std::size_t) first], fine = all / 32;
        const auto value = [&] (float coarse, float little) { return (int) (coarse * (float) all + little * (float) fine) / 16 * 16; };
        const int least = std::max<int> (16, (int) c.loop);
        if (i < 2)
            c.start = (std::uint32_t) std::clamp (value (s[0], s[1]), 0, std::max (0, (int) c.end - least));
        else if (i < 4)
            c.end = (std::uint32_t) std::clamp (all - value (1.0f - s[2], 1.0f - s[3]), std::min (all, (int) c.start + least), all);
        else
            c.loop = (std::uint32_t) std::clamp (value (s[4], s[5]), 0, (int) (c.end - c.start));
        return Answer::ofKit();
    }

    // The eight sounds of the bank, or the eight of the one it is given over to.
    auto& multi = kit.multis[(std::size_t) shownBank];
    auto& place_ = kit.now[(std::size_t) (shownBank * keysInBank + i)];
    if (multi.kind != Multi::off)
        (tunes ? multi.tunes : multi.levels)[(std::size_t) i] = (std::uint8_t) rounded (v * (float) (tunes ? topTune : topLevel));
    else if (tunes)
        place_.setSlider (rounded (v * (float) topTune));
    else
        place_.level = (std::uint8_t) rounded (v * (float) topLevel);
    if (screen == Screen::home || screen == Screen::setUpMenu)
    {
        after = screen;
        screen = Screen::graph;
    }
    return Answer::ofKit();
}

// ---- The display

bool Sp12Composer::showsCursor() const noexcept { return field.digits > 0 || field.high > field.low; }

Lcd Sp12Composer::display (const Desk& d, const Meter& meter) const noexcept
{
    Lcd lcd;
    const auto& m = d.memory;
    const auto& seg = m.current();
    const auto& song = m.currentSong();
    Pen top { lcd, 0 }, bottom { lcd, 16 };

    const auto flash = [&] (const Pen& p) { lcd.cursor = std::min (p.at, 31); };
    // A number as it is being typed, the cursor under the digit to come.
    const auto number = [&] (Pen& p, int value, int digits)
    {
        flash ({ p.lcd, p.at + field.typed });
        if (field.typed == 0)
            p.number (value, digits);
        else
        {
            p.number (field.entry, field.typed);
            for (int i = field.typed; i < digits; ++i)
                p << '_';
        }
    };
    const auto stepText = [&] (Pen& p, const Step& s, bool isLast)
    {
        switch (s.kind)
        {
            case Step::segment:   (p << "Seg ").number (s.number, 2); break;
            case Step::repeat:    p << (char) Lcd::beginRepeat; break;
            case Step::endRepeat: (p << (char) Lcd::endRepeat << ' ').number (s.number, 2); break;
            case Step::mix:       (p << "Mix #").number (s.number + 1, 1); break;
            case Step::tempo:     ((p << (char) Lcd::note << (s.number < 0 ? '-' : '+')).number (std::abs (s.number), 2) << '/').number (s.beats, 2); break;
            case Step::subSong:   (p << "SubSg ").number (s.number, 2); break;
            case Step::trigger:   p << "Tr" << clickNames[s.number]; break;
            case Step::loop:      p << "End " << (char) Lcd::endRepeat; break;
            case Step::link:      (p << "Link ").number (s.number, 2); break;
            case Step::end:       p << "End"; break;
            default:              p << (isLast ? "End" : "--"); break;
        }
    };
    const auto songLines = [&] (int step)
    {
        (top << "Song ").number (m.song, 2) << "  ";
        top.tempo (d.tempo);
        (bottom << "Step ").number (step + 1, 2) << ": ";
    };
    const auto bars = [&]
    {
        const auto& multi = d.kit.multis[(std::size_t) shownBank];
        for (int i = 0; i < keysInBank; ++i)
        {
            const auto& p = d.kit.now[(std::size_t) (shownBank * keysInBank + i)];
            const bool many = multi.kind != Multi::off;
            const int value = tunes ? (many ? multi.tunes[(std::size_t) i] : p.slider()) + 1 : ((many ? multi.levels[(std::size_t) i] : p.level) + 1) / 2;
            const auto sign = [] (int height) { return height >= 8 ? (char) Lcd::full : height > 0 ? (char) height : ' '; };
            lcd.text[(std::size_t) (2 * i)] = sign (value - 8);
            lcd.text[(std::size_t) (16 + 2 * i)] = sign (value);
        }
    };
    const auto vu = [&]
    {
        const int n = columnsOf (meter.level), peak = columnsOf (meter.peak);
        for (int i = 0; i < 16; ++i)
            lcd.text[(std::size_t) (16 + i)] = i < n ? (char) Lcd::full : i == peak - 1 ? (char) Lcd::mark : ' ';
    };
    const auto sure = [&] (Pen& p) { p << "? Y/N"; };
    const auto length = [&] (Pen& p)
    {
        if (counted >= 0)
            ((p).number ((int) (counted / seg.ticksPerBar()) % 100, 2) << " bars ").number ((int) (counted % seg.ticksPerBar()) / seg.ticksPerMark(), 2) << " beats";
        else
            ((p).number (seg.bars, 2) << " bars ").number (seg.extraBeats, 2) << " beat" << (seg.isUneven() ? '+' : 's');
    };

    switch (screen)
    {
        case Screen::message: top << topText; bottom << bottomText; break;
        case Screen::graph: bars(); break;
        case Screen::home:
            if (m.playsSong != 0)
            {
                const int step = d.running && ! edits ? d.player.step() : place;
                if (d.running && ! edits && d.player.song() != m.song)
                    (top << "Song ").number (d.player.song(), 2) << ' ';
                else if (field.typed > 0 && ! edits)
                    top << "Song " << (char) ('0' + field.entry) << "_ ";
                else
                    (top << "Song ").number (m.song, 2) << ' ';
                top.at = 9;
                top.tempo (d.tempo);
                (bottom << "Step ").number (step + 1, 2) << ": ";
                if (edits && field.typed > 0)
                    bottom << "Seg " << (char) ('0' + field.entry) << '_';
                else
                    stepText (bottom, step < song.count || d.player.song() != m.song ? m.songs[(std::size_t) (d.running && ! edits ? d.player.song() : m.song)].steps[(std::size_t) std::min (step, maxSteps - 1)] : Step {}, step >= song.count);
            }
            else
            {
                const int shown = d.running && d.player.segment() >= 0 && field.typed == 0 ? d.player.segment() : m.segment;
                top << "Seg ";
                if (field.typed > 0)
                    top << (char) ('0' + field.entry) << '_';
                else
                    top.number (shown, 2);
                top.at = 9;
                top.tempo (d.tempo);
                const auto& s = m.segments[(std::size_t) shown];
                if (d.running && d.player.segment() >= 0)
                {
                    const int t = (int) d.player.tick();
                    const bool waits = shown != m.segment && ! erases;
                    (((bottom << "Bar ").number (t / s.ticksPerBar() + 1, 2)) << (waits ? " Bt " : " Beat ")).number (t % s.ticksPerBar() / s.ticksPerMark() + 1, 2);
                    if (erases)
                        bottom << 'E';
                    else if (waits) // what comes next
                    {
                        bottom.at = 29;
                        (bottom << '>').number (m.segment, 2);
                    }
                }
                else if (s.count == 0)
                    bottom << (s.recorded != 0 ? "No sounds yet" : "Empty");
                else
                    ((((bottom).number (s.bars, 2) << " bars   ").number (s.beats, 2)) << '/').number (beatValues[s.beatValue], beatValues[s.beatValue] > 9 ? 2 : 1);
            }
            break;
        case Screen::tempo:
            top << "Tempo:";
            bottom << (char) Lcd::note << '=';
            if (field.typed == 0)
            {
                flash (bottom);
                bottom.number (d.tempo / 10, 3) << '.' << (char) ('0' + d.tempo % 10);
            }
            else
                for (int i = 0, shift = 1; i < 4; ++i)
                {
                    shift = 1;
                    for (int j = i + 1; j < field.typed; ++j)
                        shift *= 10;
                    if (i == field.typed)
                        flash (bottom);
                    bottom << (i < field.typed ? (char) ('0' + field.entry / shift % 10) : '_');
                    if (i == 2)
                        bottom << '.';
                }
            break;
        case Screen::beats: case Screen::beatValue:
            top << "Time Signature:";
            if (screen == Screen::beats)
                number (bottom, seg.beats, 2);
            else
                bottom.number (seg.beats, 2);
            bottom << '/';
            if (screen == Screen::beatValue)
                flash (bottom);
            bottom.number (beatValues[seg.beatValue], beatValues[seg.beatValue] > 9 ? 2 : 1);
            break;
        case Screen::lengthBars: case Screen::lengthBeats:
            top << "Segment Length:";
            length (bottom);
            if (counted < 0)
            {
                Pen p { lcd, screen == Screen::lengthBars ? 16 : 24 };
                number (p, field.value, 2);
            }
            break;
        case Screen::correct:   top << "Auto Correct:"; flash (bottom); bottom << correctionNames[m.correction]; break;
        case Screen::metronome: top << "Metronome:"; flash (bottom); bottom << clickNames[m.metronome]; break;
        case Screen::swing:     top << "Swing:"; flash (bottom); bottom.number (swings[seg.swing], 2) << '%'; break;
        case Screen::copyFrom:  top << "Copy Segment"; number (bottom << "From: ", field.value, 2); break;
        case Screen::copyTo:    (top << "Copy Segment ").number (first, 2); number (bottom << "To: ", field.value, 2); break;
        case Screen::copySure:  (top << "Segment ").number (second, 2) << " used"; sure (bottom << "Overwrite"); break;
        case Screen::copyTimes: (top << "Append ").number (first, 2); number (bottom << "Play times: ", field.value, 2); break;
        case Screen::erase:     top << "Erase sound or"; bottom << "segment # "; number (bottom, m.segment, 2); break;
        case Screen::eraseSegmentSure: (top << "Erase segment ").number (first, 2); sure (bottom << "Really"); break;
        case Screen::eraseSoundSure: top << "Erase " << soundNames[first]; sure (bottom << "Really"); break;
        case Screen::stepProgram:
        {
            const int t = (int) stepAt, bar = t / seg.ticksPerBar(), in = t % seg.ticksPerBar(), left = in % seg.ticksPerMark();
            ((top).number (bar + 1, 2) << '.').number (in / seg.ticksPerMark() + 1, 2);
            if (left > 0)
                (top << '+').number (left, 2);
            top.at = 9;
            top << (erases ? "Erase" : correctionNames[m.correction]);
            int shown = 0;
            for (int i = 0, at = m.firstHit (m.segment); i < seg.count; ++i)
                if (const auto& h = m.hits[(std::size_t) (at + i)]; h.tick == stepAt)
                {
                    if (shown++ < 4)
                        bottom << shortNames[h.sound] << ' ';
                }
            if (shown > 4)
                lcd.text[31] = '+';
            break;
        }
        case Screen::end:       songLines (place); bottom << "End "; flash (bottom); if (field.typed > 0) bottom << (char) ('0' + field.entry); break;
        case Screen::endSure:   top << "End Here?"; bottom << "Yes/No"; break;
        case Screen::changeKind: top << "1 Accelerando"; bottom << "2 Ritardando"; break;
        case Screen::subSong: case Screen::trigger: case Screen::repeats: case Screen::mixStep: case Screen::changeBy: case Screen::changeOver:
            songLines (place);
            if (field.typed > 0)
            {
                bottom << (screen == Screen::subSong ? "SubSg " : screen == Screen::repeats ? "x " : screen == Screen::changeBy ? (first == 1 ? "+" : "-") : "/");
                number (bottom, 0, field.digits);
            }
            else
            {
                stepText (bottom, song.steps[(std::size_t) place], false);
                lcd.cursor = screen == Screen::changeBy ? bottom.at - 5 : screen == Screen::trigger ? 27 : bottom.at - field.digits;
            }
            break;

        case Screen::setUpMenu: top << "Set-up Function?"; number (bottom << "(11-23): ", 0, 2); if (field.typed == 0) lcd.text[25] = lcd.text[26] = '_'; break;
        case Screen::multi:     top << (first == Multi::pitch ? "Multi Pitch:" : "Multi Level:"); bottom << "Select Sound"; break;
        case Screen::exitMulti: top << "Exit Multi Mode?"; bottom << "Y/N"; break;
        case Screen::dynamics:  top << "Dynamic Buttons?"; bottom << "Y/N  (now " << (d.kit.dynamicKeys != 0 ? "Yes)" : "No)"); break;
        case Screen::defineMix: top << "Save Current Mix"; number (bottom << "As Mix # ", field.value, 1); break;
        case Screen::selectMix: top << "Select Mix"; number (bottom << "Mix # ", field.value, 1); break;
        case Screen::channel: case Screen::decayTune:
            top << (screen == Screen::channel ? "Channel Assign:" : "1 Decay  2 Tune:");
            if (field.digits == 0)
                bottom << "Select Sound";
            else
            {
                bottom << soundNames[first];
                bottom.at = 25;
                if (screen == Screen::channel)
                    number (bottom << "Ch ", field.value, 1);
                else
                {
                    flash (bottom);
                    bottom << (field.value == 1 ? "Decay" : "Tune");
                }
            }
            break;
        case Screen::cutWhich: top << "Loop/Truncate:"; number (bottom << "User ", field.value, 1); break;
        case Screen::cut:
        {
            const auto& c = d.kit.cuts[(std::size_t) first];
            (top << "S=").number ((int) c.start, 5) << ' ' << soundNames[first];
            (bottom << "E=").number ((int) c.end, 5) << " L=";
            if (c.loop > 0)
                bottom.number ((int) c.loop, 5);
            else
                bottom << "NONE";
            break;
        }
        case Screen::cutKeep:     top << "Make Truncation"; sure (bottom << "Permanent"); break;
        case Screen::removeWhich: top << "Delete Sound:"; number (bottom << "User ", field.value, 1); break;
        case Screen::removeSure:  top << "Delete " << soundNames[first]; sure (bottom << "Really"); break;
        case Screen::firstStep:   top << "1st Song Step:"; number (bottom << "Step ", field.value, 2); break;
        case Screen::midiChannel: top << "MIDI Parameters"; number (bottom << "Channel ", field.value, 2); break;
        case Screen::midiMode:    top << "1 Omni  2 Poly:"; flash (bottom); bottom << (field.value == 1 ? "Omni" : "Poly"); break;
        case Screen::pitchKeys:   top << "Pitch Keys? Y/N"; bottom << "(now " << (d.kit.pitchKeys != 0 ? "Yes)" : "No)"); break;
        case Screen::special:
            if (browsed == 0)
                top << "Catalog function";
            else
                ((top).number (firstSpecial + browsed, 2) << ' ') << specialNames[browsed];
            if (field.typed > 0)
                number (bottom, 0, 2);
            else
                bottom << "Use Slider #1";
            break;
        case Screen::clearSure:     top << (first == 12 ? "Clear All" : first == 15 ? "Clear Sounds" : "Clear Sequences"); sure (bottom << "Really"); break;
        case Screen::left:          (top << "Sequence:  ").number (m.percentLeft(), 3) << '%'; (bottom << "Sound:     ").seconds (d.library.free()); break;
        case Screen::copySound:     top << "Copy Sound:"; bottom << "Select Sound"; break;
        case Screen::swapSound:     top << "Swap Sound:"; bottom << "Select Sound"; break;
        case Screen::copySoundTo: case Screen::swapSoundTo: top << soundNames[first]; bottom << "Select Sound"; break;
        case Screen::copySoundSure: case Screen::swapSoundSure:
            top << soundNames[first];
            top.at = 8;
            top << soundNames[second];
            sure (bottom << "Confirm");
            break;
        case Screen::defaultDecay: top << "Default Decay:"; flash (bottom); bottom.number (field.value, 2) << (field.value == 31 ? "  (Off)" : ""); break;
        case Screen::range:       top << "Range: " << soundNames[first]; flash (bottom); bottom << rangeNames[field.value]; break;

        case Screen::diskOrTape: top << "1 Cassette"; bottom << "2 Disk"; break;
        case Screen::diskMenu:   top << "Cassette/Disk"; bottom << "Function? "; flash (bottom); break;
        case Screen::diskSound:  top << "Load Sound:"; bottom << "Select Sound"; break;
        case Screen::diskList:
            top << soundNames[browsed];
            bottom << (d.library.isOwn (browsed) ? "Your own " : "Built in ");
            bottom.seconds (d.library.lengths[(std::size_t) browsed]);
            break;
        case Screen::syncMenu: case Screen::syncChoice:
        {
            constexpr const char* names[] = { "1 Internal", "2 MIDI Clock", "3 SMPTE: DAW", "4 Click" };
            top << "Sync Mode (1-4):";
            flash (bottom);
            bottom << names[std::clamp (field.value, 1, 4) - 1];
            break;
        }

        case Screen::meter: case Screen::gain:
            top << soundNames[sampleInto()] << (d.library.isOwn (sampleInto()) ? '*' : ' ');
            top.at = 11;
            if (screen == Screen::gain)
                flash (top);
            top << gainNames[d.kit.gainStep];
            vu();
            break;
        case Screen::sampleUser:
            top << "User ";
            number (top, field.value, 1);
            top << (d.library.isOwn (user1 + std::clamp (field.value, 1, 8) - 1) ? '*' : ' ');
            (bottom << "Channel ").number (d.kit.now[(std::size_t) (user1 + std::clamp (field.value, 1, 8) - 1)].output() + 1, 1);
            break;
        case Screen::sampleOver:    top << "Erase " << soundNames[sampleInto()]; sure (bottom << "Really"); break;
        case Screen::sampleChannel: top << soundNames[sampleInto()]; number (bottom << "Channel ", field.value, 1); break;
        case Screen::threshold:
            lcd.text[(std::size_t) field.value] = (char) Lcd::full;
            if (field.value == 0)
                (top.at = 2, top) << "Use Slider #1";
            vu();
            break;
        case Screen::sampleLength:
            ((top << "Free ").seconds (d.library.longestFor (sampleInto())));
            flash (bottom);
            ((bottom << "Length ").number (field.value / 10, 1) << '.').number (field.value % 10, 1) << 's';
            break;
        case Screen::sampling:
            top << (meter.stage == Meter::armed ? "Sample Armed" : meter.stage == Meter::sampling ? "Sampling" : meter.tooLoud ? "Sample Overload" : "Sample is good");
            vu();
            break;
    }
    return lcd;
}
} // namespace omega::sp12
