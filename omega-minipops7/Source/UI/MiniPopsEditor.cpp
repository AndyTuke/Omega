#include "UI/MiniPopsEditor.h"
#include "Plugin/MiniPopsProcessor.h"

namespace omega::minipops7
{
using namespace omega::ui;

namespace
{
// Lines, boxes and green blocks are in the face's picture (minipops7_ink in tools/panel-art/render.py): a control
// moved here moves there too.
const juce::Colour ink { 0xff20211e }, paper { 0xffe6dfc4 }, orange { 0xffc4481f }, startLight { 0xffff4030 };

constexpr int soundRow = 150, headingRow = 203, bigRow = 284, lightRowY = 452, keyRow = 506, nameRow = 548;
constexpr int firstStep = 252, stepPitch = 53, keysPerPage = 16, numPages = omega::DrumSequencer::maxSteps / keysPerPage;
constexpr int leftKeys = 94, scaleX = 190, rightKeys = 1120;
constexpr int instrumentX = 378, instrumentKnob = 60;

struct Scale { int stepsPerQuarter; const char* name; };
constexpr Scale scales[] = { { 2, "1/8" }, { 3, "1/8 T" }, { 4, "1/16" }, { 6, "1/16 T" }, { 8, "1/32" } };

int scaleIndex (int stepsPerQuarter)
{
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == stepsPerQuarter)
            return i;
    return 2;
}

// COPY and PASTE work between any two of these open in one program.
std::optional<omega::DrumPattern>& clipboard()
{
    static std::optional<omega::DrumPattern> copied;
    return copied;
}

// The thirteen names round the INSTRUMENT knob; click one to choose it.
class InstrumentNames : public juce::Component
{
public:
    InstrumentNames (std::function<void (int)> onPick, StatusBar& s) : pick (std::move (onPick)), status (s) {}

    void choose (int i) { if (i != chosen) { chosen = i; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < numInstruments; ++i)
        {
            const auto box = nameBox (i);
            if (i == chosen)
            {
                g.setColour (ink);
                g.fillRoundedRectangle (box.reduced (0.0f, 1.0f), 2.0f);
            }
            g.setColour (i == chosen ? paper : i % 2 == 0 ? ink : orange);
            g.setFont (panelFont (11.0f));
            g.drawText (instruments[(size_t) i].shortName, box, juce::Justification::centred, false);
        }
    }
    bool hitTest (int x, int y) override { return at ({ (float) x, (float) y }) >= 0; }
    void mouseDown (const juce::MouseEvent& e) override { if (const int i = at (e.position); i >= 0) pick (i); }
    void mouseMove (const juce::MouseEvent& e) override
    {
        if (const int i = at (e.position); i >= 0)
            status.show (juce::String (instruments[(size_t) i].name).toUpperCase() + ": click to put its steps on the keys");
    }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    juce::Rectangle<float> nameBox (int i) const
    {
        // Where the knob's line points for this one, on an oval, as there is more room at the sides.
        const float a = juce::MathConstants<float>::pi * (1.2f + 1.6f * (float) i / (float) (numInstruments - 1));
        const auto c = getLocalBounds().toFloat().getCentre() + juce::Point<float> (std::sin (a) * 66.0f, -std::cos (a) * 55.0f);
        return juce::Rectangle<float> (26.0f, 14.0f).withCentre (c);
    }
    int at (juce::Point<float> p) const
    {
        for (int i = 0; i < numInstruments; ++i)
            if (nameBox (i).contains (p))
                return i;
        return -1;
    }

    std::function<void (int)> pick;
    StatusBar& status;
    int chosen = 0;
};

// Which pattern the keys are showing, and what it is.
class PatternReadout : public juce::Component
{
public:
    void show (const juce::String& newText) { if (newText != text) { text = newText; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        g.setColour (OmegaLookAndFeel::ink (*this));
        g.setFont (panelFont (14.0f));
        g.drawText (text, getLocalBounds(), juce::Justification::centred, false);
    }

private:
    juce::String text;
};
} // namespace

MiniPopsEditor::MiniPopsEditor (MiniPopsProcessor& p) : PanelEditor (p), processor (p)
{
    setInk (ink, paper, orange);
    setFace ("minipops7");
    setTitlePosition (58, 50, 800, 210);
    addSound();
    addTransport();
    addPatternButtons();
    addSteps();
    addJacks();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

bool MiniPopsEditor::isWriting() const { return choiceOf ("mode") != 0; }
int MiniPopsEditor::instrument() const { return choiceOf ("instrument"); }

void MiniPopsEditor::addSound()
{
    const auto small = [this] (const char* id, const juce::String& name, int x)
    {
        knob (id, {}, x, soundRow, 48).setBody (OmegaLookAndFeel::Body::skirted);
        printLabel (name, x, soundRow - 39, 10.5f);
    };
    small ("quijadaPitch", "PITCH", 84);
    small ("quijadaLevel", "LEVEL", 172);
    small ("guiroPitch", "PITCH", 268);
    small ("guiroLevel", "LEVEL", 356);
    small ("tambourineLevel", "TAMBOURINE", 452);
    small ("balance", "BALANCE", 544);
    printLabel ("QUIJADA", 128, soundRow - 54, 11.5f);
    printLabel ("GUIRO", 312, soundRow - 54, 11.5f);
    printLegend ("BD", 520, soundRow + 33, 9.5f);
    printLegend ("CY HH", 570, soundRow + 33, 9.5f);
    small ("distortion", "DISTORTION", 956);
    small ("tone", "TONE", 1040);
    small ("distortionLevel", "LEVEL", 1124);
    printColoured ("ANALOG DRUM MACHINE", 1040, 66, 15.0f, orange);

    const auto big = [this] (const char* id, int x, int size = 74)
    {
        knob (id, {}, x, bigRow, size).setBody (OmegaLookAndFeel::Body::skirted);
    };
    printLabel ("TEMPO", 96, headingRow, 11.0f);
    big ("tempo", 96);
    printLegend ("SLOW", 58, bigRow + 52);
    printLegend ("FAST", 134, bigRow + 52);
    printLabel ("VOLUME", 1123, headingRow, 11.0f);
    big ("volume", 1123);
    printLegend ("MIN", 1086, bigRow + 52);
    printLegend ("MAX", 1160, bigRow + 52);

    printLabel ("DRUM VARIANT", 223, headingRow, 11.0f);
    printLabel ("2", 223, bigRow - 36, 12.0f);
    printLabel ("1", 223, bigRow + 36, 12.0f);
    selector ("variant", 223, bigRow, { 1, 0 }, { "", "" }, Side::left, "DRUM VARIANT: which of its two snares the snare plays, short (1) or long (2)");
    printLabel ("DISTORTION", 998, headingRow, 11.0f);
    printLabel ("ON", 998, bigRow - 36, 11.0f);
    printLabel ("OFF", 998, bigRow + 36, 11.0f);
    selector ("distortionOn", 998, bigRow, { 1, 0 }, { "", "" }, Side::left, "DISTORTION: the pedal after the mix, on (up) or off (down)");

    printLabel ("INSTRUMENT", instrumentX, headingRow, 11.0f);
    auto names = std::make_unique<InstrumentNames> ([this] (int i) { setChoice ("instrument", i); }, status);
    auto* ring = names.get();
    addCustom (std::move (names), juce::Rectangle<int> (164, 136).withCentre ({ instrumentX, bigRow }));
    knob ("instrument", {}, instrumentX, bigRow, instrumentKnob).setBody (OmegaLookAndFeel::Body::skirted);
    watch ("instrument", [ring] (float v) { ring->choose (juce::roundToInt (v)); });

    printLabel ("MODE", 569, headingRow, 11.0f);
    knob ("mode", {}, 524, bigRow, instrumentKnob).setBody (OmegaLookAndFeel::Body::skirted);
    choiceLamps ("mode", 570, bigRow - 20, { "PATTERN PLAY", "PATTERN WRITE" },
                 "MODE: the 16 keys choose a pattern (play) or put steps in it for the instrument chosen (write)", 0, 94, 20);
}

void MiniPopsEditor::addTransport()
{
    printLabel ("CLEAR", leftKeys, 384, 11.0f);
    clearKey = &led ({}, leftKeys, 410, LedButton::Look::key, startLight, 28);
    clearKey->setRestColour (colour::padBlack);
    clearKey->setHint ("CLEAR: press twice to empty this pattern. In PATTERN PLAY, press it and then a key to empty that one", &status);
    clearKey->onDown = [this] (bool)
    {
        const bool again = clearArmed;
        disarm();
        clearArmed = ! again;
        if (again)
        {
            auto p = processor.pattern (processor.selectedPattern());
            p.hits.fill (0);
            processor.setPattern (processor.selectedPattern(), p);
        }
        refresh();
    };

    auto& start = led ({}, leftKeys, keyRow, LedButton::Look::key, startLight, 46);
    start.setRestColour (colour::padBlack);
    start.setHint ("START / STOP: in a DAW with HOST SYNC on, the rhythm plays while the DAW does and this mutes it", &status);
    start.onDown = [this] (bool) { setChoice ("run", choiceOf ("run") == 0 ? 1 : 0); };
    watch ("run", [&start] (float v) { start.setLit (v > 0.5f); });
    lamp (leftKeys, 461, startLight, [this] { return processor.playingStep() >= 0 && processor.playingStep() % 4 == 0; }, 10);
    printColoured ("START / STOP", leftKeys, nameRow + 7, 11.0f, paper);

    printLabel ("PATTERN GROUP", rightKeys, 440, 11.0f);
    groupKey = &led ({}, rightKeys, 410, LedButton::Look::key, colour::accent, 28);
    groupKey->setRestColour (colour::padBlack);
    groupKey->setHint ("PATTERN GROUP: patterns I-1 to I-16 or II-1 to II-16. The original's 20 rhythms are I-13 to II-16", &status);
    groupKey->onDown = [this] (bool) { disarm(); setChoice ("pattern", (processor.selectedPattern() + 16) % numPatterns); };
    lamp (rightKeys - 32, 382, colour::bitOn, [this] { return processor.selectedPattern() < 16; }, 10);
    lamp (rightKeys + 32, 382, colour::playHead, [this] { return processor.selectedPattern() >= 16; }, 10);
    printLabel ("I", rightKeys - 20, 382, 12.0f);
    printLabel ("II", rightKeys + 18, 382, 12.0f);

    auto& tap = press ("btnTap", {}, rightKeys, keyRow, LedButton::Look::key, colour::accent, 46);
    tap.setRestColour (colour::padBlack);
    tap.setHint ("TAP: plays the chosen instrument, and in PATTERN WRITE puts it in the pattern as it goes round", &status);
    printColoured ("TAP", rightKeys, nameRow + 7, 11.0f, paper);
}

void MiniPopsEditor::addPatternButtons()
{
    const auto button = [this] (const juce::String& name, int x, bool withReadout) -> LedButton&
    {
        return led (name, x, 306, LedButton::Look::black, colour::accent, 20, 48, withReadout);
    };
    pageButton = &button ("PAGE", 698, true);
    pageButton->setHint ("PAGE: a pattern can have up to 64 steps; the keys show sixteen at a time. Click for the next, right-click for the one before", &status);
    pageButton->onDown = [this] (bool back) { page = (page + (back ? numPages - 1 : 1)) % numPages; refresh(); };

    auto& copy = button ("COPY", 749, false);
    copy.setHint ("COPY: remember this pattern", &status);
    copy.onDown = [this] (bool) { disarm(); clipboard() = processor.pattern (processor.selectedPattern()); refresh(); };
    pasteButton = &button ("PASTE", 800, false);
    pasteButton->setHint ("PASTE: put the remembered pattern here, over what is in this one", &status);
    pasteButton->onDown = [this] (bool)
    {
        disarm();
        if (clipboard())
            processor.setPattern (processor.selectedPattern(), *clipboard());
        refresh();
    };

    auto& dice = button ("RANDOM", 851, false);
    dice.setHint ("RANDOM: make up a new rhythm in this pattern, over what is in it", &status);
    dice.onDown = [this] (bool)
    {
        disarm();
        const int n = processor.selectedPattern();
        const auto now = processor.pattern (n);
        processor.setPattern (n, randomPattern ((std::uint32_t) juce::Random::getSystemRandom().nextInt(), now.length, now.stepsPerQuarter));
        refresh();
    };
    toggle ("hostSync", "HOST SYNC", 902, 306, 48);
}

void MiniPopsEditor::addSteps()
{
    scaleButton = &led ("SCALE", scaleX, 402, LedButton::Look::black, colour::accent, 20, 54, true);
    scaleButton->setHint ("SCALE: how long this pattern's steps are; T is triplets. Click or scroll for the next, right-click for the one before", &status);
    const auto change = [this] (int by)
    {
        const int n = processor.selectedPattern();
        auto p = processor.pattern (n);
        p.stepsPerQuarter = scales[(scaleIndex (p.stepsPerQuarter) + by + (int) std::size (scales)) % (int) std::size (scales)].stepsPerQuarter;
        processor.setPattern (n, p);
        refresh();
    };
    scaleButton->onDown = [change] (bool back) { change (back ? -1 : 1); };
    scaleButton->onWheel = change;

    lastStepKey = &led ({}, scaleX, keyRow, LedButton::Look::keyTall, colour::accent, 50, 30);
    lastStepKey->setRestColour (colour::keyCream);
    lastStepKey->setHint ("LAST STEP: press it, then the key to end the pattern on", &status);
    lastStepKey->onDown = [this] (bool) { const bool was = lastStepArmed; disarm(); lastStepArmed = ! was; refresh(); };
    printLabel ("LAST STEP", scaleX, nameRow, 10.5f);

    std::vector<juce::Point<int>> lights;
    for (int i = 0; i < keysPerPage; ++i)
    {
        const int x = firstStep + stepPitch * i;
        lights.push_back ({ x, lightRowY });
        auto& key = led ({}, x, keyRow, LedButton::Look::keyTall, colour::accent, 50, 30);
        key.setRestColour (colour::keyCream);
        key.setHint ([this, i]() -> juce::String
        {
            const auto n = juce::String (page * keysPerPage + i + 1);
            if (lastStepArmed) return "LAST STEP: end the pattern on step " + n;
            const auto own = MiniPopsProcessor::patternName (processor.selectedPattern() / 16 * 16 + i);
            if (! isWriting()) return clearArmed ? "CLEAR: empty pattern " + own : "PATTERN " + own + ": click to play it";
            return "STEP " + n + ": click to put " + juce::String (instruments[(size_t) instrument()].name).toLowerCase() + " on it or take it off";
        }, &status);
        key.onDown = [this, i] (bool) { stepPressed (i); };
        printColoured (juce::String (i + 1), x, nameRow, 11.0f, paper);
    }
    lightRow (std::move (lights), colour::bitOn, [this] { return stepLights(); }, 10);
    auto readout = std::make_unique<PatternReadout>();
    showPattern = [shown = readout.get()] (const juce::String& text) { shown->show (text); };
    addCustom (std::move (readout), { firstStep + 4 * stepPitch, 576, 8 * stepPitch, 20 });
}

void MiniPopsEditor::addJacks()
{
    static const auto bay = MiniPopsEngine::makePatchBay();
    patchBay (bay, { { "sync", false, 634, 116, true }, { "quijada", true, 698, 116, true }, { "guiro", true, 762, 116, true },
                     { "tambourine", true, 826, 116, true }, { "mix", true, 890, 116, true } }, false);
    printLabel ("VOICE OUT", 762, 148, 11.0f);

    constexpr int left = 1240, across = 66, top = 112, down = 74, rows = 7;
    for (int i = 0; i < numInstruments; ++i)
    {
        const auto& which = instruments[(size_t) i];
        const int x = left + i / rows * 2 * across, y = top + i % rows * down;
        patchBay (bay, { { which.id, false, (double) x, (double) y, true } }, false);
        if (i < 10) // the last three come out at the top of the panel, as on the original
            patchBay (bay, { { which.id, true, (double) x + across, (double) y, true } }, false);
    }
    patchBay (bay, { { "clock", true, left + 3.0 * across, (double) top + 6 * down, true } }, false);
    for (const int x : { left, left + 2 * across })
    {
        printLabel ("TRIG IN", x, 66, 11.0f);
        printLabel ("OUT", x + across, 66, 11.0f);
    }
}

void MiniPopsEditor::disarm() { clearArmed = lastStepArmed = false; }

void MiniPopsEditor::stepPressed (int key)
{
    const int now = processor.selectedPattern(), step = page * keysPerPage + key;
    if (lastStepArmed)
    {
        auto p = processor.pattern (now);
        p.length = step + 1;
        processor.setPattern (now, p);
    }
    else if (! isWriting())
    {
        const int wanted = now / 16 * 16 + key;
        if (clearArmed)
            processor.setPattern (wanted, omega::DrumPattern());
        else
            setChoice ("pattern", wanted);
    }
    else if (step < processor.pattern (now).length)
        processor.toggleStep (now, instrument(), step);
    disarm();
    refresh();
}

// The steps of the chosen instrument, or the pattern chosen, with the playing step blinking its light over them.
std::uint32_t MiniPopsEditor::stepLights() const
{
    const int now = processor.selectedPattern(), playing = processor.playingStep();
    if (! isWriting())
        return 1u << (now % 16);
    const auto p = processor.pattern (now);
    const auto inside = p.length >= 64 ? ~std::uint64_t { 0 } : (std::uint64_t { 1 } << p.length) - 1;
    auto bits = (std::uint32_t) ((stepsOf (p, instrument()) & inside) >> (page * keysPerPage)) & 0xffffu;
    if (playing >= 0 && processor.playingPattern() == now && playing / keysPerPage == page)
        bits ^= 1u << (playing % keysPerPage);
    return bits;
}

void MiniPopsEditor::refresh()
{
    const int now = processor.selectedPattern();
    const auto p = processor.pattern (now);
    clearKey->setLit (clearArmed);
    lastStepKey->setLit (lastStepArmed);
    pasteButton->setLit (clipboard().has_value());
    pageButton->setReadout (juce::String (page * keysPerPage + 1) + "-" + juce::String ((page + 1) * keysPerPage));
    pageButton->setLit (page > 0);
    scaleButton->setReadout (scales[scaleIndex (p.stepsPerQuarter)].name);
    showPattern ("PATTERN  " + processor.patternTitle (now) + "   |   " + juce::String (p.length) + " STEPS");
}
} // namespace omega::minipops7
