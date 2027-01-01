#include "Sequencer/Mc202Composer.h"

namespace omega::mc202
{
namespace
{
constexpr int lowestKey = 53; // the F under 3C, which is middle C
constexpr bool isBlack (int key) noexcept
{
    constexpr bool black[12] = { false, true, false, true, false, false, true, false, true, false, true, false };
    return black[(lowestKey + key) % 12];
}
// How many of its own colour stand to the left of it.
constexpr int placeInRow (int key) noexcept
{
    int n = 0;
    for (int i = 0; i < key; ++i)
        n += isBlack (i) == isBlack (key) ? 1 : 0;
    return n;
}
constexpr int stepOfKey[] = { 192, 96, 48, 24, 12, 6, 32, 16, 8 }; // the first nine white keys; the next ten are 1 to 9 and 0
constexpr int firstDigit = 9;
constexpr int digitOf (int white) noexcept { return (white - firstDigit + 1) % 10; }
enum BlackKey { rest, staccato, nonLegato, legato, tie, powerSave, stepCheck, memoryCheck, accentWay, signs, save, verify, load };

int gateOf (int step, int key) noexcept { return key == 0 ? 0 : std::max (1, step * key / 4); }

std::array<char, 5> number (char first, char second, int value) noexcept
{
    std::array<char, 5> t { first, second, ' ', ' ', ' ' };
    value = std::clamp (value, 0, 9999);
    for (int i = 4; i >= 1; --i)
    {
        t[(size_t) i] = (char) ('0' + value % 10);
        value /= 10;
        if (value == 0)
            break;
    }
    return t;
}
} // namespace

int Mc202Composer::shownNote (const Memory& m) const noexcept
{
    const int last = m.count (chosen) - 1;
    return std::clamp (now == Mode::pitch ? cursor() - 1 : cursor(), 0, std::max (0, last));
}

Mc202Composer::Answer Mc202Composer::hear (const Memory& m) const noexcept
{
    Answer a;
    if (now == Mode::pitch ? cursor() > 0 : cursor() < m.count (chosen))
        a.sounds = m.at (chosen, shownNote (m)).pitch;
    return a;
}

Mc202Composer::Answer Mc202Composer::moveBy (int notes, const Memory& m) noexcept
{
    setCursor (std::clamp (cursor() + notes, 0, m.count (chosen)));
    forgetEntry();
    return hear (m);
}

Mc202Composer::Answer Mc202Composer::moveByMeasure (int measures, const Memory& m) noexcept
{
    const int here = m.measureOf (chosen, cursor()), start = m.measureStart (chosen, here);
    // Back from the middle of a measure is to its own beginning.
    const int to = measures < 0 && cursor() > start ? here : std::max (1, here + measures);
    setCursor (to > m.measures (chosen) ? m.count (chosen) : m.measureStart (chosen, to));
    forgetEntry();
    return {};
}

bool Mc202Composer::note (int pitch, Memory& m) noexcept
{
    if (now != Mode::pitch || task == Task::realTime || task == Task::tapping)
        return false;
    const int c = std::min (cursor(), m.count (chosen));
    Event e;
    e.pitch = (std::uint8_t) std::clamp (pitch, 0, 127);
    if (task == Task::insertNotes || c == m.count (chosen))
    {
        if (! m.insert (chosen, c, e))
            return false;
    }
    else
        m.at (chosen, c).pitch = e.pitch;
    setCursor (c + 1);
    return true;
}

Mc202Composer::Answer Mc202Composer::noteKey (int key, Memory& m) noexcept
{
    const int inRow = placeInRow (key);
    const bool isDigit = ! isBlack (key) && inRow >= firstDigit;
    if (task == Task::realTime || task == Task::tapping)
    {
        if (isDigit && digitOf (inRow) > 0) // the metre, until START
            beats = digitOf (inRow);
        return {};
    }
    if (now == Mode::play || now == Mode::pitch)
    {
        Answer a;
        a.sounds = std::clamp (lowestKey + key + 12 * octave, 0, 127);
        a.changed = note (a.sounds, m);
        return a;
    }
    if (isBlack (key) && inRow <= tie)
    {
        gateKey = inRow;
        gateChosen = true;
        if (now == Mode::gate) // in STEP mode what is typed is the step, which stands
            typed = -1;
    }
    else if (isDigit)
    {
        typed = std::max (typed, 0) * 10 + digitOf (inRow);
        typed = typed > 999 ? typed % 1000 : typed;
        pendingStep = -1;
        gateChosen = gateChosen && now == Mode::step;
    }
    else if (! isBlack (key) && now == Mode::step)
    {
        pendingStep = stepOfKey[inRow];
        gateChosen = true; // the gate key used last goes on
        typed = -1;
    }
    return {};
}

Mc202Composer::Answer Mc202Composer::enter (Memory& m, bool dotted) noexcept
{
    Answer a;
    const int count = m.count (chosen);
    switch (task)
    {
        case Task::deleteNote:
            if (cursor() < count)
            {
                m.erase (chosen, cursor(), cursor() + 1);
                a.changed = true;
            }
            return a;
        case Task::deleteMeasure:
            if (cursor() < count)
            {
                const int start = m.measureStart (chosen, m.measureOf (chosen, cursor()));
                m.erase (chosen, start, m.measureEnd (chosen, start));
                setCursor (start);
                a.changed = true;
            }
            return a;
        case Task::copyMeasure:
            if (copied <= m.measures (chosen))
            {
                const int start = m.measureStart (chosen, copied), end = m.measureEnd (chosen, start);
                m.at (chosen, count - 1).set (Event::endsBar, true); // what it is added to ends there
                for (int i = start; i < end; ++i)
                    a.changed = m.insert (chosen, m.count (chosen), m.at (chosen, i)) || a.changed;
                setCursor (m.count (chosen));
                copied += a.changed ? 1 : 0;
            }
            return a;
        case Task::goToMeasure:
            if (typed > 0)
                setCursor (m.measureStart (chosen, typed));
            forgetEntry();
            task = Task::none;
            endShift();
            return hear (m);
        case Task::insertNotes:
            task = Task::none;
            endShift();
            return a;
        case Task::realTime:
        case Task::tapping:
            return a;
        case Task::none:
            break;
    }
    if ((now != Mode::step && now != Mode::gate) || cursor() >= count)
        return a;

    auto& e = m.at (chosen, cursor());
    const auto was = e;
    if (now == Mode::step)
    {
        int step = typed > 0 ? typed : pendingStep > 0 ? pendingStep : e.step;
        if (dotted)
            step = step * 3 / 2;
        e.step = (std::uint8_t) std::clamp (step, 1, longestStep);
        e.gate = gateChosen ? (std::uint8_t) gateOf (e.step, gateKey) : std::min (e.gate, e.step);
    }
    else if (typed >= 0)
        e.gate = (std::uint8_t) std::min<int> (typed, e.step);
    else if (gateChosen)
        e.gate = (std::uint8_t) gateOf (e.step, gateKey);
    a = moveBy (1, m);
    a.changed = e.step != was.step || e.gate != was.gate;
    return a;
}

Mc202Composer::Answer Mc202Composer::shiftedKey (Key key, Memory& m, bool playing) noexcept
{
    Answer a;
    if (key < numNoteKeys)
    {
        const int inRow = placeInRow (key);
        if (! isBlack (key))
        {
            if (inRow >= firstDigit)
            {
                typed = (task == Task::goToMeasure ? std::max (typed, 0) * 10 : 0) + digitOf (inRow);
                typed %= 1000;
                task = Task::goToMeasure;
            }
            return a;
        }
        task = Task::none;
        switch (inRow)
        {
            case powerSave:   word = Word::blank; break;
            case stepCheck:
                checked = word == Word::measureTicks ? checked + 1 : 1;
                if (checked > m.measures (chosen))
                    checked = 1;
                word = Word::measureTicks;
                return a; // SHIFT stays, for the next measure
            case memoryCheck: word = Word::room; break;
            case accentWay:   word = Word::accent; m.accentsFilter ^= 1; a.changed = true; break;
            case signs:       word = Word::sign; m.showsFlats ^= 1; a.changed = true; break;
            default: break; // SAVE, VERIFY and LOAD are the window's
        }
        endShift();
        return a;
    }

    forgetEntry();
    word = Word::none;
    switch (key)
    {
        case keyDown: // TAP
        case keyNorm: // REAL TIME
            if (! playing)
            {
                now = Mode::pitch;
                task = key == keyDown ? Task::tapping : Task::realTime;
                beats = 4;
            }
            break;
        case keyTempo: m.cycles ^= 1; a.changed = true; endShift(); return a;
        case keyBar:   m.muteMetronome ^= 1; a.changed = true; endShift(); return a;
        case keyStepBack: if (now != Mode::play) task = Task::deleteNote; return a;
        case keyMeasBack: if (now != Mode::play) task = Task::deleteMeasure; return a;
        case keyMeasFwd:
            if (now != Mode::play && m.count (chosen) > 0)
            {
                task = Task::copyMeasure;
                copied = m.measureOf (chosen, cursor());
            }
            return a;
        case keyStepFwd:
            if (now != Mode::play)
            {
                now = Mode::pitch;
                task = Task::insertNotes;
            }
            break;
        default: break;
    }
    endShift();
    return a;
}

Mc202Composer::Answer Mc202Composer::press (Key key, bool shifted, Memory& m, const Mc202Player& player, Mc202Recorder& recorder, bool playing) noexcept
{
    Answer a;
    if (key == keyShift)
    {
        latched = ! latched;
        word = Word::none;
        if (task != Task::realTime && task != Task::tapping && task != Task::insertNotes)
            task = Task::none;
        forgetEntry();
        return a;
    }
    // While it records, only the keys being played and the one that ends it do anything.
    if (recorder.isRunning())
    {
        if (key == keyStart || key == keyContStop || key == keyPlay)
            a.does = Answer::Does::contStop;
        else if (key == keyDown && recorder.what() == Mc202Recorder::Kind::playing)
            octave = -1;
        else if (key == keyUp)
            octave = 1;
        else if (key == keyNorm)
            octave = 0;
        else if (key < numNoteKeys)
            a.sounds = std::clamp (lowestKey + key + 12 * octave, 0, 127);
        return a;
    }
    if ((latched || shifted) && key != keyEnter && key != keyStart && key != keyContStop && key != keyPlay && key != keyEdit && key != keyChannel)
        return shiftedKey (key, m, playing);

    const bool wasEntering = task == Task::insertNotes || task == Task::realTime || task == Task::tapping;
    if (key >= numNoteKeys && key != keyEnter && ! (wasEntering && (key == keyDown || key == keyNorm || key == keyUp || key == keyBar || key == keyStart)))
    {
        task = Task::none;
        latched = false;
    }
    word = Word::none;
    if (key < numNoteKeys)
        return noteKey (key, m);

    switch (key)
    {
        case keyDown: octave = -1; break;
        case keyNorm: octave = 0; break;
        case keyUp:   octave = 1; break;
        case keyChannel: chosen = 1 - chosen; forgetEntry(); break;
        case keyPlay: now = Mode::play; forgetEntry(); break;
        case keyEdit:
            if (now == Mode::play && playing) // where it is now
                setCursor (std::max (0, player.channel (chosen).now));
            now = now == Mode::play || now == Mode::gate ? Mode::pitch : now == Mode::pitch ? Mode::step : Mode::gate;
            forgetEntry();
            break;
        case keyTempo: word = Word::tempo; break;
        case keyStepBack: return moveBy (-1, m);
        case keyStepFwd:  return moveBy (1, m);
        case keyMeasBack:
        case keyMeasFwd:
            word = Word::measure;
            heldWord = key;
            return moveByMeasure (key == keyMeasBack ? -1 : 1, m);
        case keyContStop: a.does = Answer::Does::contStop; break;
        case keyStart:
            a.does = task == Task::realTime || task == Task::tapping ? Answer::Does::record : Answer::Does::start;
            if (a.does == Answer::Does::start && ! playing)
                now = Mode::play;
            break;
        case keyBar:
            if (now == Mode::step)
                return enter (m, true);
            if (now == Mode::pitch && cursor() > 0 && cursor() <= m.count (chosen))
            {
                auto& e = m.at (chosen, cursor() - 1);
                e.set (Event::endsBar, ! e.is (Event::endsBar));
                a.changed = true;
            }
            break;
        case keyEnter: return enter (m, false);
        case keyTapPorta:
        case keyTapAccent:
        {
            // While it plays, the note that sounds; else the one shown.
            const int at = now == Mode::play ? (playing ? player.channel (chosen).now : -1) : shownNote (m);
            if (at < 0 || at >= m.count (chosen))
                break;
            auto& e = m.at (chosen, at);
            const auto flag = key == keyTapPorta ? Event::slides : Event::accented;
            e.set (flag, now == Mode::play || ! e.is (flag));
            a.changed = true;
            break;
        }
        default: break;
    }
    return a;
}

void Mc202Composer::release (Key key) noexcept
{
    if (key == heldWord)
    {
        heldWord = numKeys;
        if (word == Word::measure)
            word = Word::none;
    }
}

Display5 Mc202Composer::display (const Memory& m, const Mc202Player& player, const Mc202Recorder& recorder, bool playing, int tempo) const noexcept
{
    Display5 d;
    d.mode = now;
    d.cycle = m.cycles != 0;
    d.shifted = latched;
    const char ch = (char) ('1' + chosen);
    const int count = m.count (chosen);
    d.text = { ch, '-', '-', '-', '-' };
    const int at = now == Mode::play ? (playing ? player.channel (chosen).now : -1) : count > 0 && cursor() <= count ? shownNote (m) : -1;
    if (at >= 0 && at < count)
    {
        d.slides = m.at (chosen, at).is (Event::slides);
        d.accented = m.at (chosen, at).is (Event::accented);
    }

    if (recorder.isRunning())
    {
        d.text = number (ch, '-', recorder.barNow());
        return d;
    }
    switch (task)
    {
        case Task::deleteNote:    d.text = number ('d', '-', cursor() < count ? cursor() - m.measureStart (chosen, m.measureOf (chosen, cursor())) + 1 : 0); return d;
        case Task::deleteMeasure: d.text = number ('d', '-', cursor() < count ? m.measureOf (chosen, cursor()) : 0); return d;
        case Task::copyMeasure:   d.text = number ('C', '-', copied); return d;
        case Task::realTime:      d.text = number (ch, '-', beats); return d;
        case Task::tapping:       d.text = number (ch, ' ', beats); return d;
        case Task::goToMeasure:   d.text = number (ch, '-', typed); return d;
        case Task::insertNotes:
        case Task::none: break;
    }
    switch (word)
    {
        case Word::tempo:        d.text = number (' ', ' ', tempo); return d;
        case Word::accent:       d.text = { ' ', ' ', ' ', m.accentsFilter != 0 ? 'F' : ' ', 'A' }; return d;
        case Word::sign:         d.text = { ' ', ' ', ' ', ' ', m.showsFlats != 0 ? '_' : '^' }; return d;
        case Word::room:         d.text = number (' ', ' ', m.roomLeft()); return d;
        case Word::blank:        d.text = { ' ', ' ', ' ', ' ', ' ' }; return d;
        case Word::measure:      d.text = number (ch, '-', m.measureOf (chosen, cursor())); return d;
        case Word::measureTicks:
        {
            const int start = m.measureStart (chosen, checked);
            d.text = number (ch, '-', m.ticksBetween (chosen, start, m.measureEnd (chosen, start)));
            return d;
        }
        case Word::none: break;
    }

    if (count == 0)
        return d;
    switch (now)
    {
        case Mode::play: d.text = number (ch, '-', playing ? player.channel (chosen).measure : m.measureOf (chosen, cursor())); break;
        case Mode::pitch:
        {
            const int pitch = m.at (chosen, shownNote (m)).pitch;
            const bool flats = m.showsFlats != 0;
            const bool black = isBlack (pitch % 12 + 12 * 12 - lowestKey);
            const char letter = (flats ? "CddEEFGGAAbb" : "CCddEFFGGAAb")[pitch % 12];
            const int octaveShown = pitch / 12 - 2;
            d.text = { ch, task == Task::insertNotes ? 'i' : '-', octaveShown < 0 ? '-' : (char) ('0' + octaveShown), letter, black ? flats ? '_' : '^' : '-' };
            break;
        }
        case Mode::step:
        case Mode::gate:
        {
            const bool step = now == Mode::step;
            const char second = step ? (char) ('0' + gateKey) : '-';
            if (cursor() >= count)
            {
                d.text = { ch, second, '-', '-', '-' };
                break;
            }
            const auto& e = m.at (chosen, cursor());
            d.text = number (ch, second, typed >= 0 ? typed : step ? (pendingStep > 0 ? pendingStep : e.step) : gateChosen ? gateOf (e.step, gateKey) : e.gate);
            break;
        }
    }
    return d;
}
} // namespace omega::mc202
