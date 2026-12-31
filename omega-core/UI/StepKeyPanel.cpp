#include "UI/StepKeyPanel.h"
#include "UI/PrintedWord.h"

#include <map>

namespace omega::ui
{
namespace
{
constexpr int keysPerPage = 16, maxPages = DrumSequencer::maxSteps / keysPerPage;

// SCALE's four places: how many steps make a quarter note, by the row of bars each points to.
struct Scale { int stepsPerQuarter; const char* name; };
constexpr Scale scales[] = { { 4, "sixteenths" }, { 8, "thirty-seconds" }, { 3, "eighth triplets" }, { 6, "sixteenth triplets" } };

int scaleIndex (int stepsPerQuarter)
{
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == stepsPerQuarter)
            return i;
    return 0;
}

// CPY and PST work between any two of the same machine open in one program; another's rows would land on the wrong drums.
std::optional<DrumPattern>& clipboardOf (const omega::ProcessorBase& p)
{
    static std::map<juce::String, std::optional<DrumPattern>> copied;
    return copied[p.getProductInfo().typeId];
}
} // namespace

StepKeyPanel::StepKeyPanel (RhythmBoxProcessor& p, const Layout& l) : PanelEditor (p), processor (p), layout (l) {}

void StepKeyPanel::buildKeys()
{
    addTransport();
    addSteps();
}

void StepKeyPanel::start()
{
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

void StepKeyPanel::word (Box area, std::function<juce::String()> hint, std::function<void()> clicked)
{
    addCustom (std::make_unique<PrintedWord> (status, std::move (hint), std::move (clicked)), onPanel (area));
}

void StepKeyPanel::changeGroup() { setChoice ("pattern", (processor.selectedPattern() + 16) % DrumSequencer::numPatterns); }

void StepKeyPanel::addTransport()
{
    const auto key = [this] (Place p, LedButton::Look look, int height, juce::Colour own) -> LedButton&
    {
        const auto c = spot (p);
        return led ({}, c.x, c.y, look, colour::accent, height).setLook (look, height).setBare().setRestColour (own);
    };
    clearKey = &key (layout.clear, LedButton::Look::keyBroad, 30, layout.clearKey);
    clearKey->setHint ([this]
    {
        if (inSong())
            return processor.songMode() == SongMode::write ? "D.C. / BAR RESET: back to bar 1. While it plays: the next WRITE is the last bar, and the track goes round from there. " + describeSong()
                                                           : "BAR RESET: START begins at bar 1 again. " + describeSong();
        const auto other = otherClearHint();
        return other.isNotEmpty() ? other : juce::String ("CLEAR: press twice to empty this pattern. Then START / STOP makes a random one. In PATTERN PLAY, CLEAR and then a key empties that one");
    }, &status);
    clearKey->onDown = [this] (bool)
    {
        if (inSong())
            return clearInSong();
        if (useClear())
            return;
        if (armed != Armed::clear)
            return arm (Armed::clear);
        auto p = processor.pattern (processor.selectedPattern());
        p.hits.fill (0);
        p.accents = 0;
        edit (p);
    };

    auto& start = key (layout.start, LedButton::Look::keyBlock, 52, layout.startKey);
    start.setHint ("START / STOP: in a DAW the rhythm plays while the DAW does, and this stops it or brings it back in time", &status);
    start.onDown = [this] (bool)
    {
        if (armed == Armed::clear)
            return randomise();
        processor.toggleRun();
    };
    const auto running = spot (layout.startLamp);
    // Blinking on the beat while it plays.
    lamp (running.x, running.y, redLight, [this]
    {
        const int step = processor.playingStep();
        return step >= 0 ? step % processor.playingStepsPerQuarter() == 0 : processor.runIsOn(); // on, with no step yet: waiting for a pulse
    }, 13);

    word (layout.randWord, [this] { return canEdit() ? juce::String ("RAND: make up a new rhythm in this pattern, over what is in it") : ownPatternsOnly ("RAND"); }, [this] { if (! inSong()) randomise(); });

    auto& group = key (layout.group, LedButton::Look::keyBroad, 30, layout.groupKey);
    group.setHint ([this]
    {
        return processor.songMode() == SongMode::write ? "PATTERN GROUP: I or II. After FUNCTION it puts the sign on this bar, or takes it off, for D.S. to go back to. " + describeSong() : groupHint();
    }, &status);
    group.onDown = [this] (bool)
    {
        if (inSong() && (armed == Armed::lastStep || processor.songMode() == SongMode::play))
            return signInSong();
        arm (Armed::nothing);
        changeGroup();
        refresh();
    };
    const auto one = spot (layout.groupOne), two = spot (layout.groupTwo);
    const auto second = [this] { return processor.playingBar() >= 0 && processor.songMode() == SongMode::play ? processor.playingPattern() >= 16 : inSong() ? processor.selectedPattern() >= 16 : isSecondGroup(); };
    lamp (one.x, one.y, redLight, [second] { return ! second(); }, 13);
    lamp (two.x, two.y, greenLight, [second] { return second(); }, 13);

    word (layout.syncWord, []
          { return juce::String ("SYNC: click, then a step key. 1 to 4: INT is the TEMPO knob, MIDI and USB follow the DAW, TRIG waits for SYNC IN. 5 to 8: SYNC IN's pulses"); },
          [this] { arm (armed == Armed::sync ? Armed::nothing : Armed::sync); });

    const auto at = spot (layout.tap);
    auto& tap = press ("btnTap", {}, at.x, at.y, LedButton::Look::keyBlock, colour::accent, 52);
    tap.setLook (LedButton::Look::keyBlock, 52).setBare().setRestColour (layout.tapKey);
    tap.setHint ([this]
    {
        return processor.songMode() == SongMode::write  ? "WRITE / NEXT: puts " + processor.patternTitle (processor.selectedPattern()) + " in this bar and goes on. " + describeSong()
               : processor.songMode() == SongMode::play ? "D.S.: when this bar ends, back to the bar with the sign. " + describeSong()
                                                        : juce::String ("TAP: plays the chosen instrument, and in PATTERN WRITE puts it in the pattern as it goes round");
    }, &status);
    tap.onDown = [this, sound = tap.onDown] (bool secondary) { inSong() ? tapInSong() : sound (secondary); };
}

void StepKeyPanel::addSteps()
{
    auto slide = std::make_unique<SlideSwitch> (status, 4, false, 12.0f, [this] (int place)
    {
        if (inSong())
            return refreshScale();
        auto p = processor.pattern (processor.selectedPattern());
        p.stepsPerQuarter = scales[place].stepsPerQuarter;
        edit (p);
    });
    slide->setHint ([this]
    {
        const int place = scaleIndex (processor.pattern (processor.selectedPattern()).stepsPerQuarter);
        if (! canEdit())
            return ownPatternsOnly ("SCALE");
        return "SCALE " + juce::String (place + 1) + ": this pattern's steps are " + scales[place].name + "; the bars beside it show where the beats fall";
    });
    refreshScale = [this, shown = slide.get()] { shown->show (scaleIndex (processor.pattern (processor.selectedPattern()).stepsPerQuarter)); };
    addCustom (std::move (slide), juce::Rectangle<int> (30, 72).withCentre (spot (layout.scale)));

    const auto key = [this] (float px, juce::Colour own) -> LedButton&
    {
        const auto c = spot ({ px, layout.keyRow });
        return led ({}, c.x, c.y, LedButton::Look::keyTall, colour::accent, 52, 30).setBare().setRestColour (own);
    };
    const auto lastStep = [this]
    {
        typed = 0;
        if (inSong() || ! useFunction())
            arm (armed == Armed::lastStep ? Armed::nothing : Armed::lastStep);
    };
    const auto lastStepHint = [this] { if (inSong()) return "BAR: press FUNCTION, and the lamps show the bar's number. Then type another on the keys, such as 1, 2 for bar 12. " + describeSong(); const auto other = otherFunctionHint(); return other.isNotEmpty() ? other : "LAST STEP: press FUNCTION, then the key the pattern should end on. Now " + describePattern(); };
    functionKey = &key (layout.function.x, layout.functionKey);
    functionKey->setHint (lastStepHint, &status);
    functionKey->onDown = [lastStep] (bool) { lastStep(); };
    word (layout.lastStepWord, lastStepHint, lastStep);

    std::vector<juce::Point<int>> lights;
    std::vector<juce::Component*> bars;
    for (int i = 0; i < keysPerPage; ++i)
    {
        const float px = layout.firstKey + layout.keyPitch * (float) i;
        lights.push_back (spot ({ px, layout.lampRow }));
        auto& k = key (px, layout.keys[i]);
        k.setHint ([this, i] { return stepHint (i); }, &status);
        k.onDown = [this, i] (bool secondary) { stepPressed (i, secondary); };
        k.onWheel = [this] (int direction) { showPage (page - direction); };

        auto bar = std::make_unique<PrintedWord> (status, [this, i] { return barHint (i); }, [this, i] { barWordPressed (i); });
        bar->onPaint = [this, i] (juce::Graphics& g)
        {
            layout.paintBarWord (g, i, i == page && processor.pattern (processor.selectedPattern()).length > keysPerPage);
        };
        bars.push_back (bar.get());
        addCustom (std::move (bar), layout.barBox (i).toNearestInt().expanded (1));
    }
    refreshBars = [bars] { for (auto* b : bars) b->repaint(); };
    lightRow (std::move (lights), redLight, [this] { return stepLights(); }, 12);
}

juce::String StepKeyPanel::ownPatternsOnly (const juce::String& what) { return what + ": for patterns of your own. Turn MODE to PATTERN PLAY or PATTERN WRITE first"; }

void StepKeyPanel::arm (Armed next)
{
    armed = next;
    refresh();
}

void StepKeyPanel::showPage (int wanted)
{
    const int pages = (processor.pattern (processor.selectedPattern()).length + keysPerPage - 1) / keysPerPage;
    page = juce::jlimit (0, armed == Armed::lastStep ? maxPages - 1 : pages - 1, wanted);
    refreshBars();
}

void StepKeyPanel::edit (const DrumPattern& p)
{
    if (canEdit())
        processor.setPattern (processor.selectedPattern(), p);
    arm (Armed::nothing);
    showPage (page);
    refreshScale(); // a switch moved for nothing goes back
}

void StepKeyPanel::randomise()
{
    const auto now = processor.pattern (processor.selectedPattern());
    edit (processor.madeUpPattern ((std::uint32_t) juce::Random::getSystemRandom().nextInt(), now.length, now.stepsPerQuarter));
}

void StepKeyPanel::stepPressed (int key, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * keysPerPage + key;
    if (inSong() && armed != Armed::sync)
    {
        if (armed == Armed::lastStep)
            pressInSong (key);
        else if (secondary && useKey (key, true)) {}
        else if (processor.songMode() == SongMode::write)
            setChoice ("pattern", now / 16 * 16 + key);
        return refresh();
    }
    auto p = processor.pattern (now);
    switch (armed)
    {
        case Armed::lastStep:
            p.length = step + 1;
            return edit (p);
        case Armed::sync:
            if (key < numSyncSources)
                setChoice ("sync", key);
            else if (key < numSyncSources + (int) syncRates.size())
                setChoice ("syncRate", key - numSyncSources);
            else
                arm (Armed::nothing);
            return;
        case Armed::clear:
            if (! isWriting() && canEdit())
                processor.setPattern (now / 16 * 16 + key, DrumPattern());
            return arm (Armed::nothing);
        case Armed::nothing:
            break;
    }
    if (useKey (key, secondary))
        return refresh();
    if (! isWriting())
        setChoice ("pattern", now / 16 * 16 + key);
    else if (step < p.length)
        processor.toggleStep (now, step);
    refresh();
}

void StepKeyPanel::barWordPressed (int key)
{
    const int now = processor.selectedPattern();
    if (inSong())
    {
        if (key < 12 && armed != Armed::lastStep)
        {
            typed = 0;
            arm (Armed::lastStep);
        }
        pressInSong (key);
        return refresh();
    }
    if (! canEdit())
        return;
    if (key < maxPages)
        return showPage (key);
    if (key == 12)
        clipboardOf (processor) = processor.pattern (now);
    else if (key == 13 && clipboardOf (processor))
        edit (*clipboardOf (processor));
    else if (key == 14)
        edit (DrumPattern());
}

juce::String StepKeyPanel::describePattern() const
{
    const int now = processor.selectedPattern();
    return processor.patternTitle (now) + ", " + juce::String (processor.pattern (now).length) + " steps";
}

juce::String StepKeyPanel::stepHint (int key) const
{
    const auto n = juce::String (page * keysPerPage + key + 1);
    static const char* sync[] = { "INT: its own TEMPO knob, or a MIDI clock when one comes in", "MIDI: follow the DAW or a MIDI clock", "USB: the same as MIDI here", "TRIG: a step only when SYNC IN says so",
                                  "1PPS: SYNC IN has a pulse for every step", "2PPQ: SYNC IN has 2 pulses a quarter note", "24PPQ: SYNC IN has 24 pulses a quarter note", "48PPQ: SYNC IN has 48 pulses a quarter note" };
    if (armed == Armed::sync)
        return key < 8 ? juce::String (sync[key]) : juce::String ("SYNC: done");
    if (inSong())
        return songKeyHint (key);
    if (armed == Armed::lastStep)
        return "LAST STEP: end the pattern on step " + n;
    if (const auto other = otherKeyHint (key); other.isNotEmpty())
        return other;
    if (! isWriting())
    {
        const int which = processor.selectedPattern() / 16 * 16 + key;
        return (armed == Armed::clear ? "CLEAR: empty pattern " : "PATTERN ") + processor.patternTitle (which);
    }
    return "STEP " + n + " of " + describePattern() + ": click to put " + processor.chosenName().toLowerCase() + " on it or take it off";
}

juce::String StepKeyPanel::barHint (int key) const
{
    if (inSong())
        return songKeyHint (key, true);
    if (! canEdit())
        return ownPatternsOnly ("BAR, CPY, PST and DEL");
    const int length = processor.pattern (processor.selectedPattern()).length;
    if (key < maxPages)
        return key * keysPerPage < length || armed == Armed::lastStep
                   ? "BAR " + juce::String (key + 1) + ": put steps " + juce::String (key * keysPerPage + 1) + " to " + juce::String ((key + 1) * keysPerPage) + " on the keys"
                   : "BAR " + juce::String (key + 1) + ": this pattern has " + juce::String (length) + " steps. FUNCTION, this, then a key makes it longer";
    switch (key)
    {
        case 12: return "CPY: remember " + describePattern();
        case 13: return clipboardOf (processor) ? "PST: put the remembered pattern here, over " + describePattern() : juce::String ("PST: nothing has been copied yet");
        case 14: return "DEL: empty " + describePattern();
        default: return "For tracks: turn MODE to TRACK WRITE or TRACK PLAY";
    }
}

// The steps of the chosen instrument with the playing step blinking its light over them; or the pattern chosen; or the
// SYNC settings while they are being chosen.
std::uint32_t StepKeyPanel::stepLights() const
{
    if (armed == Armed::sync)
        return 1u << choiceOf ("sync") | 1u << (numSyncSources + choiceOf ("syncRate"));
    if (inSong())
        return songLights();
    if (const auto other = otherLights(); other && armed == Armed::nothing)
        return *other;
    const int now = processor.selectedPattern(), playing = processor.playingStep();
    if (! isWriting() && armed != Armed::lastStep)
        return 1u << (now % 16);
    const auto p = processor.pattern (now);
    if (armed == Armed::lastStep)
        return (p.length - 1) / keysPerPage == page ? 1u << ((p.length - 1) % keysPerPage) : 0u;
    const auto inside = p.length >= 64 ? ~std::uint64_t { 0 } : (std::uint64_t { 1 } << p.length) - 1;
    auto bits = (std::uint32_t) ((processor.chosenSteps (p) & inside) >> (page * keysPerPage)) & 0xffffu;
    if (playing >= 0 && processor.playingPattern() == now && playing / keysPerPage == page)
        bits ^= 1u << (playing % keysPerPage);
    return bits;
}

// ---- Songs

juce::String StepKeyPanel::trackWriteHint() { return "TRACK WRITE: a song made of patterns. Choose a pattern, then WRITE / NEXT puts it in the bar and goes on. The INSTRUMENT knob chooses the track"; }
juce::String StepKeyPanel::trackPlayHint() { return "TRACK PLAY: plays the track the INSTRUMENT knob is at, round and round"; }

int StepKeyPanel::shownBarNumber() const
{
    const int playing = processor.playingBar();
    return 1 + (processor.songMode() == SongMode::write ? writer.bar() : playing >= 0 ? playing : processor.getFirstBar());
}

juce::String StepKeyPanel::describeSong() const
{
    const int song = processor.songNow(), length = processor.songs().length (song), sign = processor.songs().sign (song);
    return "Track " + juce::String (song + 1) + (length == 0 ? juce::String (" is empty") : ", bar " + juce::String (shownBarNumber()) + " of " + juce::String (length))
           + (sign >= 0 ? ", sign on bar " + juce::String (sign + 1) : juce::String());
}

// The pattern parameter takes the bar's pattern, so that is what plays and what the keys show.
void StepKeyPanel::goToBar (int bar)
{
    const int song = processor.songNow();
    writer.goTo (processor.songs(), song, bar);
    if (const int there = processor.songs().pattern (song, writer.bar()); there >= 0)
        setChoice ("pattern", there);
}

void StepKeyPanel::pressInSong (int key)
{
    auto& songs = processor.songs();
    const int song = processor.songNow();
    const bool writes = processor.songMode() == SongMode::write;
    if (key < 12) // 1 to 9, 0, 100, 200
    {
        typed = key < 10 ? typed / 100 * 100 + typed % 10 * 10 + (key + 1) % 10 : typed % 100 + (key == 10 ? 100 : 200);
        if (typed == 0)
            return;
        if (writes)
            goToBar (typed - 1);
        else if (processor.playingBar() < 0)
            processor.setFirstBar (std::min (typed, songs.length (song)) - 1);
        return;
    }
    if (! writes)
        return;
    const int bar = writer.bar(), chosen = processor.selectedPattern();
    if (key == 12)
        copiedBar = chosen;
    else if (key == 13 && copiedBar >= 0)
        songs.setBar (song, bar, copiedBar);
    else if (key == 14)
        songs.removeBar (song, bar);
    else if (key == 15)
        songs.insertBar (song, bar, chosen);
    if (key != 12)
    {
        processor.tellHostOfEdit();
        goToBar (bar);
    }
}

void StepKeyPanel::clearInSong()
{
    arm (Armed::nothing);
    if (processor.songMode() == SongMode::play)
        processor.setFirstBar (0);
    else if (processor.playingStep() >= 0 && writer.bar() > 0 && ! writer.isEnding())
        writer.endWithNext();
    else
        goToBar (0);
    refresh();
}

void StepKeyPanel::tapInSong()
{
    arm (Armed::nothing);
    if (processor.songMode() == SongMode::play)
        return processor.leapToSign();
    if (writer.write (processor.songs(), processor.songNow(), processor.selectedPattern()))
        processor.tellHostOfEdit();
    goToBar (writer.bar());
    refresh();
}

void StepKeyPanel::signInSong()
{
    auto& songs = processor.songs();
    const int song = processor.songNow();
    if (processor.songMode() != SongMode::write)
        return;
    songs.setSign (song, songs.sign (song) == writer.bar() ? -1 : writer.bar());
    processor.tellHostOfEdit();
    arm (Armed::nothing);
}

// The pattern of the bar; or after FUNCTION the bar's number, whose last figure blinks.
std::uint32_t StepKeyPanel::songLights() const
{
    if (armed != Armed::lastStep)
        return 1u << ((processor.songMode() == SongMode::play && processor.playingBar() >= 0 ? processor.playingPattern() : processor.selectedPattern()) % 16);
    const int number = shownBarNumber();
    const auto lampOf = [] (int figure) { return 1u << ((figure + 9) % 10); };
    std::uint32_t bits = number >= 200 ? 1u << 11 : number >= 100 ? 1u << 10 : 0u;
    if (const int tens = number / 10 % 10; tens > 0)
        bits |= lampOf (tens);
    return juce::Time::getMillisecondCounter() / 250 % 2 == 0 ? bits | lampOf (number % 10) : bits & ~lampOf (number % 10);
}

juce::String StepKeyPanel::songKeyHint (int key, bool isBarWord) const
{
    if (! isBarWord && armed != Armed::lastStep)
        return processor.songMode() == SongMode::write ? "PATTERN " + processor.patternTitle (processor.selectedPattern() / 16 * 16 + key) + ", for this bar. " + describeSong()
                                                       : trackPlayHint() + ". " + describeSong();
    if (key < 12)
        return "BAR: type its number, such as 1, 2 for bar 12, or 100, 3 for bar 103. " + describeSong();
    if (processor.songMode() == SongMode::play)
        return "For TRACK WRITE. " + describeSong();
    static const char* words[] = { "CPY: remember this bar's pattern. ", "PST: put the remembered pattern in this bar. ", "DEL: take this bar out. ", "INS: put another bar in before this one, with the pattern chosen. " };
    return words[key - 12] + describeSong();
}

void StepKeyPanel::refresh()
{
    // The TRACK places, or another track, begin at bar 1.
    if (const auto now = std::pair { processor.songMode(), inSong() ? processor.songNow() : -1 }; now != shownSong)
    {
        shownSong = now;
        armed = Armed::nothing;
        processor.setFirstBar (0);
        if (now.first == SongMode::write)
            goToBar (0);
    }
    clearKey->setLit (armed == Armed::clear || (inSong() && writer.isEnding()));
    functionKey->setLit (inSong() ? armed == Armed::lastStep : otherFunctionLight().value_or (armed == Armed::lastStep));
    refreshScale();
    const int length = processor.pattern (processor.selectedPattern()).length;
    if (armed != Armed::lastStep)
        page = juce::jlimit (0, (length - 1) / keysPerPage, page);
    if (const auto now = std::pair { page, length > keysPerPage }; now != shownBar)
    {
        shownBar = now;
        refreshBars();
    }
    refreshMore();
}
} // namespace omega::ui
