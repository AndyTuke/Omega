#include "UI/DesignerPanel.h"

namespace omega::ui
{
namespace
{
const juce::Colour red { 0xffff3a30 }, ghost { 0xff35292a }, dimRed { 0xff8a2a22 }, yellow { 0xffffd400 }, green { 0xff4de070 };
constexpr const char* dataIds[] = { "tempo", "swing", "chance", "flam" };
constexpr const char* dataNames[] = { "TEMPO", "SWING", "PROB", "FLAM" };
} // namespace

// Four red digits behind a dark window. The wheel over it turns what it shows.
class DesignerPanel::Digits : public juce::Component
{
public:
    static constexpr int width = 138, height = 50;
    Digits (StatusBar& s, std::function<juce::String()> h, std::function<void (int)> turned) : status (s), hint (std::move (h)), onTurn (std::move (turned)) {}
    void show (const juce::String& what)
    {
        if (what == text)
            return;
        text = what;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const float shrink = (float) getWidth() / (float) width;
        g.addTransform (juce::AffineTransform::scale (shrink));
        const auto r = getLocalBounds().toFloat() / shrink;
        // A black moulded bezel, its edges turned to the light and away from it, round a dark red window set into it.
        g.setGradientFill ({ juce::Colour (0xff2b2b2e), r.getX(), r.getY(), juce::Colour (0xff0c0c0d), r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 2.5f);
        g.setGradientFill ({ juce::Colour (0xff18181a), r.getX(), r.getY(), juce::Colour (0xff101011), r.getRight(), r.getBottom(), false });
        g.fillRoundedRectangle (r.reduced (1.3f), 2.0f);
        const auto window = r.reduced (8.0f, 6.0f);
        g.setGradientFill ({ juce::Colour (0xff050304), window.getX(), window.getY(), juce::Colour (0xff343032), window.getX(), window.getBottom(), false });
        g.fillRect (window.expanded (0.8f));
        g.setGradientFill ({ juce::Colour (0xff170f10), window.getX(), window.getY(), juce::Colour (0xff261b1c), window.getRight(), window.getBottom(), false });
        g.fillRect (window);

        // Right-aligned, a point belonging to the digit before it.
        std::array<juce::juce_wchar, 4> shown { ' ', ' ', ' ', ' ' };
        std::array<bool, 4> point {};
        int place = 3;
        for (int i = text.length(); --i >= 0 && place >= 0;)
            if (text[i] == '.')
                point[(size_t) place] = true;
            else
                shown[(size_t) place--] = text[i];
        constexpr float pitch = 28.0f;
        for (int i = 0; i < 4; ++i)
            paintDigit (g, r.getCentre().translated (((float) i - 1.5f) * pitch - 1.0f, 0.0f), segmentsOf (shown[(size_t) i]), point[(size_t) i]);
        // The room in the glass: a faint slanting sheen.
        juce::Path sheen;
        sheen.addQuadrilateral (window.getX(), window.getY(), window.getX() + window.getWidth() * 0.62f, window.getY(),
                                window.getX() + window.getWidth() * 0.44f, window.getBottom(), window.getX(), window.getBottom());
        g.setGradientFill ({ juce::Colours::white.withAlpha (0.075f), window.getX(), window.getY(), juce::Colours::white.withAlpha (0.015f), window.getX(), window.getBottom(), false });
        g.fillPath (sheen);
    }
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (wheelScroll::passesOn (e))
            return juce::Component::mouseWheelMove (e, w);
        if (w.deltaY != 0.0f)
            onTurn (w.deltaY > 0.0f ? 1 : -1);
        status.show (hint());
    }

private:
    // Bits: top, top right, bottom right, bottom, bottom left, top left, middle.
    static int segmentsOf (juce::juce_wchar c)
    {
        constexpr int numbers[] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
        if (c >= '0' && c <= '9')
            return numbers[c - '0'];
        switch (c)
        {
            case 'A': return 0x77;
            case 'b': return 0x7c;
            case 'F': return 0x71;
            case 'L': return 0x38;
            case 'r': return 0x50;
            case 't': return 0x78;
            case '-': return 0x40;
            default:  return 0;
        }
    }
    static void paintDigit (juce::Graphics& g, juce::Point<float> c, int lit, bool point)
    {
        constexpr float w = 8.0f, h = 14.5f, half = 1.9f, gap = 0.9f; // to the middles of its segments
        const auto lean = juce::AffineTransform::translation (-c.x, -c.y).sheared (-0.10f, 0.0f).translated (c.x, c.y);
        const auto segment = [&] (int bit, juce::Point<float> from, juce::Point<float> to)
        {
            const auto along = (to - from) / from.getDistanceFrom (to), side = juce::Point<float> (-along.y, along.x);
            const auto a = c + from + along * gap, b = c + to - along * gap;
            juce::Path p;
            p.startNewSubPath (a);
            p.lineTo (a + (along + side) * half);
            p.lineTo (b + (side - along) * half);
            p.lineTo (b);
            p.lineTo (b - (along + side) * half);
            p.lineTo (a + (along - side) * half);
            p.closeSubPath();
            const bool on = (lit >> bit & 1) != 0;
            if (on)
            {
                g.setColour (red.withAlpha (0.20f));
                g.strokePath (p, juce::PathStrokeType (3.0f), lean);
            }
            g.setColour (on ? red : ghost);
            g.fillPath (p, lean);
        };
        segment (0, { -w, -h }, { w, -h });
        segment (1, { w, -h }, { w, 0 });
        segment (2, { w, 0 }, { w, h });
        segment (3, { w, h }, { -w, h });
        segment (4, { -w, h }, { -w, 0 });
        segment (5, { -w, 0 }, { -w, -h });
        segment (6, { -w, 0 }, { w, 0 });
        g.setColour (point ? red : ghost);
        g.fillEllipse (juce::Rectangle<float> (3.8f, 3.8f).withCentre (c.translated (w + 4.6f, h)));
    }

    StatusBar& status;
    std::function<juce::String()> hint;
    std::function<void (int)> onTurn;
    juce::String text;
};

DesignerPanel::DesignerPanel (DrumMachineProcessor& p, const Layout& places) : DrumPanelBase (p, places.picture, places.channelKeysName), layout (places)
{
    jassert (p.machine().numVoices == p.machine().numChannels);
    setCaps (layout.cap, layout.capLine);
    if (layout.drums)
        setDrums (layout.capLine);
}

void DesignerPanel::build()
{
    const bool sounds = processor.machine().sounds;
    if (sounds)
    {
        round ("volume", layout.master);
        deadKnob (layout.phones, 1.57f, "PHONES: the level of the original's headphone socket, which is not here");
        addFilter (layout.cutoff, layout.resonance, layout.highPass, layout.filterOn, layout.attack, layout.sustain, layout.signalLamp);
    }
    addEditAndMode();
    addDisplay();
    addScrolling();
    addRepeats();
    addMixKeys (layout.mute, layout.solo, Look::framedWide, sounds ? std::optional (layout.send) : std::nullopt, layout.sendName);
    addTransport (layout.record, layout.stop, layout.play, layout.namesOverKeys ? Look::framedWide : Look::framedBroad);
    playKey->setLitColour (green);
    addStepKeys();
}

void DesignerPanel::addEditAndMode()
{
    smallKey (layout.edit[0], "SAVE", fixed ("SAVE: keep the sound and all 32 patterns as a preset. A project keeps them by itself")).onDown = [this] (bool) { savePreset(); };
    addCopyAndErase (layout.edit[1], layout.edit[2], [this]
    {
        return armed == Armed::copy ? juce::String ("COPY: now press the step key of the pattern to put it in; << and >> go to the other sixteen")
                                    : juce::String ("COPY: remember this pattern, then press a step key to put it there. Right-click: put the last one copied here");
    }, fixed ("ERASE: press twice to empty this pattern. Or press it and then a drum's key to erase that drum"));
    smallKey (layout.edit[3], "DUMP", fixed ("DUMP: for sending patterns out of the original by MIDI. It does nothing here"));

    key (layout.modes[0], Look::framedWide, "SONG", fixed ("SONG: patterns in a row. Not here yet"));
    static constexpr struct { const char *name, *hint; } modes[] = {
        { "PATTERN", "PATTERN: the step keys choose a pattern, from the next time round. << and >> go to the other sixteen" },
        { "STEP", "STEP: the step keys put the chosen drum on a step, or take it off" } };
    for (int m = 0; m < 2; ++m)
    {
        auto& k = key (layout.modes[(size_t) m + 1], Look::framedWide, modes[m].name, fixed (modes[m].hint));
        k.setLitColour (yellow);
        k.onDown = [this, m] (bool) { setChoice ("mode", m); arm (Armed::nothing); };
        watch ("mode", [&k, m] (float v) { k.setLit (juce::roundToInt (v) == m); });
    }

    auto& sync = key (layout.sync, layout.namesOverKeys ? Look::framedMini : Look::framedSmall, {}, [this]
    {
        if (processor.isOnTrigger())
            return juce::String ("SYNC:  TRIG  |  a cable in SYNC IN sets the pace while it is there");
        return juce::String ("SYNC:  ") + (choiceOf ("hostSync") != 0 ? "USB" : "INT") + "  |  USB plays with the DAW, at its tempo; INT at the machine's own. A MIDI clock is followed whenever one arrives";
    });
    sync.setRestColour (juce::Colour (0xffd4d6de));
    if (! layout.namesOverKeys)
        sync.drawSign = [] (juce::Graphics& g, juce::Point<float> c) // two arrows going round
    {
        for (const float way : { -1.0f, 1.0f })
        {
            juce::Path p;
            p.startNewSubPath (c.translated (way * -4.0f, way * 5.0f));
            p.lineTo (c.translated (way * 11.0f, way * 5.0f));
            p.lineTo (c.translated (way * 11.0f, way * -1.0f));
            g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::mitered));
            juce::Path head;
            head.addTriangle (c.translated (way * 11.0f, way * -5.5f), c.translated (way * 14.5f, way * -0.5f), c.translated (way * 7.5f, way * -0.5f));
            g.fillPath (head);
        }
    };
    sync.onDown = [this] (bool) { setChoice ("hostSync", 1 - choiceOf ("hostSync")); };
    const auto syncLamp = [this] (int which, std::function<bool()> isLit)
    {
        const auto at = spot (layout.syncLamps[(size_t) which]);
        lamp (at.x, at.y, red, std::move (isLit), 8).setOblong();
    };
    syncLamp (0, [this] { return choiceOf ("hostSync") == 0 && ! processor.isOnTrigger() && ! processor.isOnMidiClock(); });
    syncLamp (1, [this] { return processor.isOnMidiClock() && ! processor.isOnTrigger(); });
    syncLamp (2, [this] { return choiceOf ("hostSync") != 0 && ! processor.isOnTrigger() && ! processor.isOnMidiClock(); });
    syncLamp (3, [this] { return processor.isOnTrigger(); });
}

void DesignerPanel::addDisplay()
{
    key (layout.tap, layout.namesOverKeys ? Look::framedWide : Look::framedBroad, layout.namesOverKeys ? "TAP" : "TAP/\nHOLD", fixed ("TAP: click three times or more in time to set the tempo")).onDown = [this] (bool) { data = tempoData; tapTempo(); refresh(); };
    const auto hint = [this] { return hasJob() ? job->hint() : juce::String (dataNames[data]) + ":  " + parameter (dataIds[data])->getCurrentValueAsText() + "  |  turn DATA, or scroll here"; };
    auto window = std::make_unique<Digits> (status, hint, [this] (int by) { changeData (by); });
    digits = window.get();
    addCustom (std::move (window), juce::Rectangle<int> (juce::roundToInt (Digits::width * layout.displayScale), juce::roundToInt (Digits::height * layout.displayScale)).withCentre (spot (layout.display)));
    auto wheel = std::make_unique<EndlessKnob> (status, hint, [this] (int by) { changeData (by); });
    if (layout.drums)
        wheel->setDrum (layout.capLine);
    else if (layout.dataSize > 0)
        wheel->setCap (layout.cap, layout.cap);
    const int size = layout.dataSize > 0 ? layout.dataSize : layout.drums ? 36 : 42;
    addCustom (std::move (wheel), juce::Rectangle<int> (size, size).withCentre (spot (layout.data)));

    auto& mode = key (layout.dataMode, layout.namesOverKeys ? Look::framedMini : Look::framedWide, layout.namesOverKeys ? "" : "DATA MODE", [this]
    {
        static constexpr const char* what[] = { "the machine's own tempo", "holds back every second step; 50 % is straight", "how often the steps marked with PROB play", "how far apart the two hits of a flam are" };
        const bool canBeEarly = data == swingData && parameter ("swing")->getNormalisableRange().start < 0.5f;
        return "DATA MODE:  " + juce::String (dataNames[data]) + ", " + (canBeEarly ? "every second step later, or earlier below 50 %, which is straight" : what[data]) + "  |  click for the next";
    });
    mode.onDown = [this] (bool back) { data = (data + (back ? numData - 1 : 1)) % numData; refresh(); };
    mode.onWheel = [this] (int by) { data = juce::negativeAwareModulo (data + by, (int) numData); refresh(); };
    for (int i = 0; i < numData; ++i)
    {
        const auto at = spot (layout.dataLamps[(size_t) i]);
        lamp (at.x, at.y, red, [this, i] { return data == i; }, 8).setOblong();
    }
}

void DesignerPanel::addScrolling()
{
    scrollKey = &key (layout.scroll, layout.namesOverKeys ? Look::framedMini : Look::framedBroad, layout.namesOverKeys ? "" : "AUTO\nSCROLL", [this]
    {
        return juce::String ("AUTO SCROLL:  ") + (following ? "On" : "Off") + "  |  the step keys turn their page with the playing step";
    });
    scrollKey->onDown = [this] (bool) { following = ! following; refresh(); };
    const auto pageKey = [this] (Place at, int by)
    {
        auto& k = key (at, layout.namesOverKeys ? Look::framedMini : Look::framedSmall, {}, [this, by]
        {
            return juce::String (by < 0 ? "<<" : ">>") + (isChoosingPatterns() ? ": the other sixteen patterns" : ": the sixteen steps " + juce::String (by < 0 ? "before" : "after") + " these");
        });
        if (! layout.namesOverKeys)
            k.drawSign = twoTriangles ((float) by);
        k.onDown = [this, by] (bool)
        {
            const auto was = armed; // COPY can put a pattern in the other bank
            if (isChoosingPatterns())
            {
                choosePatternNumber (processor.selectedPattern() + keysPerPage);
                arm (was);
            }
            else
                turnPage (by);
        };
    };
    pageKey (layout.back, -1);
    pageKey (layout.forward, 1);
    lengthKey = &key (layout.length, layout.namesOverKeys ? Look::framedMini : Look::framedWide, layout.namesOverKeys ? "" : "LENGTH", [this]
    {
        return "LENGTH:  " + juce::String (processor.sequencer().lengthOf (processor.selectedPattern())) + " steps  |  press it, then the step key to end the pattern on. << and >> reach longer ones, up to 64 steps";
    });
    lengthKey->onDown = [this] (bool) { arm (armed == Armed::length ? Armed::nothing : Armed::length); };
    for (int i = 0; i < 4; ++i)
    {
        const auto at = spot (layout.pageLamps[(size_t) i]);
        lamp (at.x, at.y, whiteLight, [this, i] { return (isChoosingPatterns() ? processor.selectedPattern() / keysPerPage : page) == i; }, 8).setOblong();
    }
}

void DesignerPanel::addRepeats()
{
    for (int i = 0; i < 4; ++i)
    {
        const auto name = juce::String (1 << i);
        auto& k = key (layout.counts[(size_t) i], layout.namesOverKeys ? Look::framedMini : Look::framedSmall, {}, [this, name]
        {
            if (armed == Armed::repeats) return name + ": RPT marks steps to play this many times";
            return name + ": while TRIGGER is held, " + (countsAreNotes ? "the chosen drum plays this many times a step" : "this many steps go round and round") + ". Press again for none";
        });
        k.onDown = [this, i] (bool) { countPressed (i); };
        countKeys[(size_t) i] = &k;
        const auto at = spot (layout.countLamps[(size_t) i]);
        lamp (at.x, at.y, red, [this, i] { return countShown() == i; }, 8).setOblong();
    }
    const auto repeat = [this] (Place at, bool notes, const char* id, const char* name, const char* what)
    {
        auto& k = key (at, layout.namesOverKeys ? Look::framedMini : Look::framedSmall, juce::String::charToString (0x2014), [this, id, name, what] { return repeatHint (id, name, what); });
        k.onDown = [this, notes, id] (bool off)
        {
            countsAreNotes = notes;
            if (off)
                setChoice (id, 0);
            refresh();
        };
        return &k;
    };
    stepRepeatKey = repeat (layout.stepRepeat, false, "stepRepeat", "STEP REPEAT", "the keys 1 2 4 8 set how many steps go round while TRIGGER is held. Right-click: none");
    noteRepeatKey = repeat (layout.noteRepeat, true, "noteRepeat", "NOTE REPEAT", "the keys 1 2 4 8 set how often the chosen drum plays in a step while TRIGGER is held. Right-click: none");
    addFillAndTrigger (layout.fill, layout.trigger, Look::framedWide, layout.namesOverKeys ? Look::framedWide : Look::framedBroad, layout.namesOverKeys ? "AUTOFILL" : "AUTO FILL", "TRIGGER");
}

void DesignerPanel::addStepKeys()
{
    settingsKey = &key (layout.settings, Look::framedWide, "SETTINGS", [this]
    {
        return juce::String (isMarking() ? "SETTINGS: press it for the step keys to be steps again"
                                         : "SETTINGS: press it, then a step key for what is printed over that: RAND, PROB, FLAM, RPT, POLY, or how long the steps are");
    });
    settingsKey->onDown = [this] (bool) { arm (armed == Armed::settings || isMarking() ? Armed::nothing : Armed::settings); };
    if (layout.accent)
    {
        accentKey = &key (*layout.accent, Look::framedMini, {}, [this] { return juce::String ("ACCENT:  ") + (accentNew ? "On" : "Off") + "  |  new steps have an accent. A step pressed again has one too, and a third press takes it off"; });
        accentKey->onDown = [this] (bool) { accentNew = ! accentNew; refresh(); };
    }
    for (int i = 0; i < keysPerPage; ++i)
    {
        auto& k = key (layout.steps[(size_t) i], layout.stepLook, {}, [this, i] { return stepKeyHint (i); }).setLook (layout.stepLook, layout.stepHeight);
        k.setRestColour (layout.stepColours[(size_t) i]);
        k.onDown = [this, i] (bool secondary) { stepKeyPressed (i, secondary); };
        stepKeys[(size_t) i] = &k;
    }
}

// ---- The drums' keys

void DesignerPanel::useChannelKey (int c, bool secondary)
{
    if (secondary)
        processor.hitPad (c, DrumMachineProcessor::loud);
    chooseVoice (c);
}

juce::String DesignerPanel::channelKeyHint (int c) const
{
    return processor.voiceName (c).toUpperCase() + ": click to put its steps on the step keys, right-click to play it";
}

std::optional<juce::Colour> DesignerPanel::channelKeyLight (int c) const { return c == voice() ? std::optional (whiteLight) : std::nullopt; }

juce::String DesignerPanel::fillHint() const
{
    return "AUTO FILL: fill " + juce::String (choiceOf ("fill") + 1) + " plays from here to the end of the bar, while a pattern plays. To choose another, right-click INTRO/FILL IN 1 to 4 in PATTERN mode";
}

// ---- What the step keys do

int DesignerPanel::lengthOfVoice() const
{
    const auto p = processor.sequencer().pattern (processor.selectedPattern());
    const int own = p.lengths[(size_t) voice()];
    return own > 0 ? own : p.length;
}

void DesignerPanel::stepKeyPressed (int i, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * keysPerPage + i, pattern = now / patternsPerBank * patternsPerBank + i;
    auto& patterns = processor.sequencer();
    if (armed == Armed::settings)
        return useFunction (i, secondary);
    if (isMarking())
        return markStep (step);
    if (armed == Armed::length)
    {
        setLength (step + 1);
        say (juce::String (step + 1));
    }
    else if (isChoosingPatterns())
    {
        if (armed == Armed::copy)
            pasteInto (pattern);
        else if (secondary && i >= firstFill)
        {
            setChoice ("fill", i - firstFill);
            say ("F-" + juce::String (i - firstFill + 1));
            return refresh();
        }
        choosePatternNumber (pattern);
    }
    else if (step < lengthOfVoice())
    {
        const auto was = stepOf (patterns.pattern (now), voice(), step);
        const auto first = accentNew ? Loudness::soft : Loudness::loud, second = accentNew ? Loudness::loud : Loudness::soft; // soft: with an accent
        processor.setStep (now, voice(), step, was == Loudness::off ? first : was == first && canAccentSteps() ? second : Loudness::off);
        processor.patternChanged();
    }
    arm (Armed::nothing);
}

void DesignerPanel::useFunction (int which, bool secondary)
{
    if (useOwnFunction (which))
        return;
    if (which >= firstScale)
    {
        setScale (which - firstScale);
        static constexpr const char* names[] = { "8", "8t", "16", "16t", "32" };
        say (names[which - firstScale]);
    }
    switch (which)
    {
        case filter:  setChoice ("filterOn", 1 - choiceOf ("filterOn")); break;
        case random:  return randomise (secondary);
        case poly:    return arm (Armed::poly);
        case chance:  data = chanceData; return arm (Armed::chance);
        case flam:    data = flamData; return arm (Armed::flam);
        case repeats: return arm (Armed::repeats);
        default: break; // the rest are for the original's sockets
    }
    arm (Armed::nothing);
}

// PROB, FLAM and RPT mark a step for the chosen drum, putting a hit there if there is none; POLY gives the drum a length of its own.
void DesignerPanel::markStep (int step)
{
    if (hasJob())
    {
        if (job->useStep)
            job->useStep (step);
        return refresh();
    }
    const int now = processor.selectedPattern(), v = voice();
    auto& patterns = processor.sequencer();
    const auto p = patterns.pattern (now);
    if (armed == Armed::poly)
    {
        patterns.setVoiceLength (now, v, step + 1 == p.length || step + 1 == p.lengths[(size_t) v] ? 0 : step + 1);
        say ("L-" + juce::String (lengthOfVoice()).paddedLeft ('0', 2));
    }
    else if (step < lengthOfVoice())
    {
        const auto isOn = [&] (std::uint64_t row) { return (row >> step & 1) != 0; };
        if (! isOn (p.hits[(size_t) v]))
            processor.setStep (now, v, step, Loudness::loud);
        if (armed == Armed::chance)    patterns.setChance (now, v, step, ! isOn (p.maybe[(size_t) v]));
        else if (armed == Armed::flam) patterns.setFlam (now, v, step, ! isOn (p.flam[(size_t) v]));
        else
        {
            const int before = 1 << ((int) isOn (p.twice[(size_t) v]) + 2 * (int) isOn (p.often[(size_t) v]));
            patterns.setTimes (now, v, step, before == 1 << markTimes ? 1 : 1 << markTimes);
        }
    }
    processor.patternChanged();
    refresh();
}

juce::String DesignerPanel::stepKeyHint (int i) const
{
    const int now = processor.selectedPattern(), step = page * keysPerPage + i;
    const auto number = juce::String (step + 1), drum = processor.voiceName (voice()).toLowerCase();
    if (armed == Armed::settings && ownFunctionHint (i).isNotEmpty())
        return ownFunctionHint (i);
    if (hasJob())
        return job->stepHint ? job->stepHint (step) : job->hint();
    if (armed == Armed::settings)
    {
        static constexpr const char* functions[] = {
            "MIDI: for the original's MIDI sockets. A MIDI clock is followed whenever one arrives", "USB: for the original's own socket. SYNC chooses whether to follow the DAW",
            "CLOCK: for the original's sync sockets, which are not here", "MAP: for the notes the original sends. The notes it hears here are the usual drum notes", "PREFS: nothing here needs it",
            "FILTER: on or off, the same as the ON key", "POLY: then press the step key the chosen drum's own round ends on", "RAND: new steps for the chosen drum. Right-click: for every drum",
            "PROB: then press the steps that should only play sometimes", "FLAM: then press the steps that should be a quick double hit", "RPT: then press the steps that should play 2, 4 or 8 times" };
        return i < firstScale ? juce::String (functions[i]) : juce::String (scales[i - firstScale].name) + ": how long this pattern's steps are; T is triplets";
    }
    if (armed == Armed::poly)    return "POLY: " + drum + " goes round after step " + number + ". Press its last step again for the pattern's own length. SETTINGS when done";
    if (armed == Armed::chance)  return "PROB: step " + number + " of " + drum + " plays only sometimes; DATA sets how often. SETTINGS when done";
    if (armed == Armed::flam)    return "FLAM: step " + number + " of " + drum + " is a quick double hit; DATA sets how quick. SETTINGS when done";
    if (armed == Armed::repeats) return "RPT: step " + number + " of " + drum + " plays " + juce::String (1 << markTimes) + " times; the keys 1 2 4 8 set how many. SETTINGS when done";
    if (armed == Armed::length)  return "LENGTH: end the pattern on step " + number;
    if (isChoosingPatterns())
    {
        const auto pattern = processor.patternTitle (now / patternsPerBank * patternsPerBank + i);
        return armed == Armed::copy ? "COPY: put it in " + pattern
             : "PATTERN " + pattern + ": click to play it" + (i >= firstFill ? ", right-click for AUTO FILL to play this one" : "");
    }
    return "STEP " + number + ": click for " + drum + (canAccentSteps() ? ", again for an accent of its own, once more to take it off" : ", again to take it off");
}

void DesignerPanel::showStepKey (int i)
{
    auto& k = *stepKeys[(size_t) i];
    const int now = processor.selectedPattern(), step = page * keysPerPage + i;
    const auto light = [&k] (bool on, juce::Colour c = red) { k.setLitColour (c); k.setLit (on); };
    if (armed == Armed::settings)
        return light (i == firstScale + scaleIndex() || (i == filter && processor.machine().sounds && choiceOf ("filterOn") != 0));
    if (armed == Armed::length)
        return light (step == processor.sequencer().lengthOf (now) - 1);
    if (isChoosingPatterns())
    {
        const bool isPlaying = processor.playingStep() >= 0 && processor.playingPattern() == now / patternsPerBank * patternsPerBank + i;
        const bool chosen = now % patternsPerBank == i;
        return light (chosen || isPlaying, chosen ? red : green);
    }
    if (hasJob() && job->isStepLit)
        return light (job->isStepLit (step));
    if (armed == Armed::poly)
        return light (step == lengthOfVoice() - 1);
    const auto p = processor.sequencer().pattern (now);
    const auto v = (size_t) voice();
    const auto isOn = [step] (std::uint64_t row) { return (row >> step & 1) != 0; };
    const bool hit = step < lengthOfVoice() && isOn (p.hits[v]);
    if (isMarking() && ! hasJob())
    {
        const bool marked = isOn (armed == Armed::chance ? p.maybe[v] : armed == Armed::flam ? p.flam[v] : p.twice[v] | p.often[v]);
        return light (hit, marked ? red : dimRed);
    }
    // The playing step runs along as a light, or a gap in the lit ones.
    const bool here = processor.playingPattern() == now && processor.playingStep() == step;
    light (hit != here, hit && ! here && canAccentSteps() && ! isOn (p.soft[v]) ? dimRed : red);
}

void DesignerPanel::turnPage (int by)
{
    // Setting a length can go past the pattern's end; looking at it cannot.
    const int pages = armed == Armed::length || armed == Armed::poly ? DrumSequencer::maxSteps / keysPerPage
                                                                     : (processor.sequencer().lengthOf (processor.selectedPattern()) + keysPerPage - 1) / keysPerPage;
    following = false;
    page = (page + by + pages) % pages;
    refresh();
}

// ---- The 1 2 4 8 keys, the number and the wheel

void DesignerPanel::countPressed (int which)
{
    if (armed == Armed::repeats)
        markTimes = which;
    else
    {
        const char* id = countsAreNotes ? "noteRepeat" : "stepRepeat";
        setChoice (id, choiceOf (id) == which + 1 ? 0 : which + 1);
    }
    refresh();
}

int DesignerPanel::countShown() const { return armed == Armed::repeats ? markTimes : choiceOf (countsAreNotes ? "noteRepeat" : "stepRepeat") - 1; }

void DesignerPanel::changeData (int steps)
{
    if (hasJob())
    {
        messageTicks = 0;
        job->turn (steps);
        return refresh();
    }
    static constexpr float sizes[] = { 1.0f, 0.01f, 0.01f, 1.0f }; // a beat a minute, a percent, or a place
    const auto& range = parameter (dataIds[data])->getNormalisableRange();
    messageTicks = 0;
    addToDial (dataIds[data], (float) steps * sizes[data] / (range.end - range.start));
    refresh();
}

juce::String DesignerPanel::dataText() const
{
    if (hasJob())
        return job->text();
    const float value = parameter (dataIds[data])->convertFrom0to1 (parameter (dataIds[data])->getValue());
    return data == tempoData ? juce::String (value, 1) : data == swingData ? juce::String (value * 100.0f, 1) : juce::String (juce::roundToInt (data == chanceData ? value * 100.0f : value));
}

void DesignerPanel::say (const juce::String& fourDigits)
{
    message = fourDigits;
    messageTicks = 24; // of the 20 Hz timer
}

void DesignerPanel::refresh()
{
    const int now = processor.selectedPattern(), playing = processor.playingStep(), length = processor.sequencer().lengthOf (now);
    if (armed != Armed::length && armed != Armed::poly)
    {
        if (following && playing >= 0 && processor.playingPattern() == now)
            page = playing / keysPerPage;
        page = juce::jmin (page, (length - 1) / keysPerPage);
    }
    if (now != shownPattern)
    {
        if (shownPattern >= 0)
            say (juce::String (now < patternsPerBank ? "A-" : "b-") + juce::String (now % patternsPerBank + 1).paddedLeft ('0', 2));
        shownPattern = now;
    }
    messageTicks = juce::jmax (0, messageTicks - 1);
    digits->show (messageTicks > 0 ? message : dataText());

    showSharedKeys();
    showChannelKeys();
    lengthKey->setLit (armed == Armed::length);
    settingsKey->setLit (armed == Armed::settings || isMarking());
    scrollKey->setLit (following);
    if (accentKey != nullptr)
        accentKey->setLit (accentNew);
    stepRepeatKey->setLit (! countsAreNotes && armed != Armed::repeats);
    noteRepeatKey->setLit (countsAreNotes && armed != Armed::repeats);
    for (int i = 0; i < 4; ++i)
        countKeys[(size_t) i]->setLit (countShown() == i);
    for (int i = 0; i < keysPerPage; ++i)
        showStepKey (i);
}
} // namespace omega::ui
