#include "UI/MiniPopsEditor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "UI/MiniPopsPrint.h"

namespace omega::minipops7
{
using namespace omega::ui;

namespace
{
constexpr int keysPerPage = 16, maxPages = omega::DrumSequencer::maxSteps / keysPerPage;
constexpr float bigRow = 618.0f, lampRow = 1012.0f, keyRow = 1096.0f;
constexpr int smallKnob = 58, bigKnob = 89; // the space for each; the knob fills 93 % of it

const juce::Colour startLight { 0xffff3040 }, groupLight { 0xff40e060 }, powerLight { 0xffffc21a }, whiteKey { 0xfffffcf8 }, darkKey { 0xff505052 };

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

// CPY and PST work between any two of these open in one program.
std::optional<omega::DrumPattern>& clipboard()
{
    static std::optional<omega::DrumPattern> copied;
    return copied;
}

// A word printed on the panel that can be clicked.
class Word : public juce::Component
{
public:
    Word (StatusBar& s, std::function<juce::String()> hintToShow, std::function<void()> clicked)
        : status (s), hint (std::move (hintToShow)), onClick (std::move (clicked)) {}
    std::function<void (juce::Graphics&)> onPaint;

    void paint (juce::Graphics& g) override
    {
        if (! onPaint)
            return;
        g.setOrigin (-getPosition());
        onPaint (g);
    }
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    void mouseDown (const juce::MouseEvent&) override
    {
        if (onClick)
            onClick();
        status.show (hint());
    }

private:
    StatusBar& status;
    std::function<juce::String()> hint;
    std::function<void()> onClick;
};

// The slide switch, 1 at the bottom to 4 at the top.
class ScaleSwitch : public juce::Component
{
public:
    ScaleSwitch (StatusBar& s, std::function<void (int)> pick) : status (s), onPick (std::move (pick)) {}
    void show (int place) { if (place != shown) { shown = place; repaint(); } }

    void paint (juce::Graphics& g) override { art::slideCap (g, { (float) getWidth() * 0.5f, yOf (shown) }); }
    void mouseDown (const juce::MouseEvent& e) override { pick (nearest (e.position.y)); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (nearest (e.position.y)); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (wheelScroll::passesOn (e))
            Component::mouseWheelMove (e, wheel);
        else if (wheel.deltaY != 0.0f)
            pick (juce::jlimit (0, 3, shown + (wheel.deltaY > 0.0f ? 1 : -1)));
    }
    void mouseEnter (const juce::MouseEvent&) override { announce(); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    float yOf (int place) const { return (float) getHeight() * 0.5f + (1.5f - (float) place) * 12.0f; }
    int nearest (float y) const { return juce::jlimit (0, 3, juce::roundToInt (1.5f - (y - (float) getHeight() * 0.5f) / 12.0f)); }
    void pick (int place)
    {
        if (place != shown)
            onPick (place);
        announce();
    }
    void announce() { status.show ("SCALE " + juce::String (shown + 1) + ": this pattern's steps are " + scales[shown].name + "; the bars beside it show where the beats fall"); }

    StatusBar& status;
    std::function<void (int)> onPick;
    int shown = 0;
};
} // namespace

MiniPopsEditor::MiniPopsEditor (MiniPopsProcessor& p) : PanelEditor (p), processor (p)
{
    setInk (print::ink, print::paper, print::orange);
    setFace ("minipops7", true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), lip = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, lip); });
    addSound();
    addInstrumentAndMode();
    addTransport();
    addSteps();
    addSockets();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

bool MiniPopsEditor::isWriting() const { return choiceOf ("mode") != 0; }
int MiniPopsEditor::instrument() const { return choiceOf ("instrument"); }

void MiniPopsEditor::addSound()
{
    constexpr float pi = juce::MathConstants<float>::pi;
    const auto place = [this] (const char* id, float px, float py, int size)
    {
        const auto c = print::spot (px, py);
        auto& k = knob (id, {}, c.x, c.y, size);
        k.setBody (OmegaLookAndFeel::Body::facet);
        k.setTravel (pi * (2.0f - 5.0f / 6.0f), pi * (2.0f + 5.0f / 6.0f)); // from the first printed mark to the last
    };
    struct Small { const char* id; float px; };
    for (const auto& s : { Small { "quijadaPitch", 156 }, { "quijadaLevel", 355 }, { "guiroPitch", 555 }, { "guiroLevel", 754 }, { "tambourineLevel", 954 },
                           { "balance", 1153 }, { "distortion", 1951 }, { "tone", 2152 }, { "distortionLevel", 2350 } })
        place (s.id, s.px, 334, smallKnob);
    place ("tempo", 155, bigRow, bigKnob);
    place ("volume", 2350, bigRow, bigKnob);

    const auto variant = print::spot (429, bigRow), pedal = print::spot (2078, bigRow);
    selector ("variant", variant.x, variant.y, { 1, 0 }, { "", "" }, Side::left, "DRUM VARIANT: which of its two snares the snare plays, short (1) or long (2)").setLever (variant);
    selector ("distortionOn", pedal.x, pedal.y, { 1, 0 }, { "", "" }, Side::left, "DISTORTION: the pedal after the mix, on (up) or off (down)").setLever (pedal);
    const auto power = print::spot (1705, 450);
    lamp (power.x, power.y, powerLight, [] { return true; }, 14);
}

void MiniPopsEditor::addInstrumentAndMode()
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    const auto word = [this] (juce::Rectangle<float> area, std::function<juce::String()> hint, std::function<void()> clicked)
    {
        addCustom (std::make_unique<Word> (status, std::move (hint), std::move (clicked)), area.toNearestInt());
    };

    // The names, under the numbers' own places so that both can be clicked.
    struct Area { float l, t, r, b; };
    static constexpr Area areas[numInstruments] = {
        { 575, 604, 640, 632 }, { 575, 571, 642, 599 }, { 588, 541, 653, 568 }, { 612, 516, 674, 540 }, { 612, 492, 702, 515 }, { 566, 516, 602, 540 },
        { 556, 474, 590, 500 }, { 902, 476, 938, 502 }, { 807, 493, 900, 516 }, { 834, 517, 900, 540 }, { 855, 541, 928, 568 }, { 866, 572, 946, 599 }, { 868, 604, 944, 632 } };
    for (int i = 0; i < numInstruments; ++i)
        word (print::box (areas[i].l, areas[i].t, areas[i].r, areas[i].b),
              [i] { return juce::String (instruments[(size_t) i].name).toUpperCase() + ": click to put its steps on the keys"; },
              [this, i] { setChoice ("instrument", i); });
    const auto chooser = print::spot (755, bigRow), mode = print::spot (1154, bigRow);
    auto& k = knob ("instrument", {}, chooser.x, chooser.y, bigKnob);
    k.setBody (OmegaLookAndFeel::Body::bar);
    k.setTravel (270.0f * degree, 450.0f * degree);

    // Songs come later, so MODE turns between its two pattern places.
    word (print::box (1230, 508, 1445, 602), [] { return juce::String ("TRACK: a song made of patterns. Not here yet"); }, {});
    word (print::box (1262, 638, 1450, 668), [] { return juce::String ("PATTERN PLAY: the 16 keys choose which pattern plays"); }, [this] { setChoice ("mode", 0); });
    word (print::box (1230, 696, 1330, 728), [] { return juce::String ("PATTERN WRITE: the 16 keys put steps in for the instrument chosen"); }, [this] { setChoice ("mode", 1); });
    auto& m = knob ("mode", {}, mode.x, mode.y, bigKnob);
    m.setBody (OmegaLookAndFeel::Body::bar);
    m.setTravel (464.0f * degree, 490.0f * degree);
}

void MiniPopsEditor::addTransport()
{
    const auto key = [this] (float px, float py, LedButton::Look look, int height) -> LedButton&
    {
        const auto c = print::spot (px, py);
        return led ({}, c.x, c.y, look, colour::accent, height).setLook (look, height).setBare().setRestColour (darkKey);
    };
    clearKey = &key (156, 933, LedButton::Look::keyBroad, 30);
    clearKey->setHint ("CLEAR: press twice to empty this pattern. Then START / STOP makes a random one. In PATTERN PLAY, CLEAR and then a key empties that one", &status);
    clearKey->onDown = [this] (bool)
    {
        if (armed != Armed::clear)
            return arm (Armed::clear);
        auto p = processor.pattern (processor.selectedPattern());
        p.hits.fill (0);
        edit (p);
    };

    auto& start = key (156, keyRow, LedButton::Look::keyBlock, 52);
    start.setHint ("START / STOP: when following a DAW, press it once and the rhythm plays whenever the DAW does; press again to mute it", &status);
    start.onDown = [this] (bool)
    {
        if (armed == Armed::clear)
            return randomise();
        processor.toggleRun();
    };
    const auto running = print::spot (156, lampRow);
    // Lit once started, waiting for the DAW; blinking on the beat while it plays.
    lamp (running.x, running.y, startLight, [this]
    {
        const int step = processor.playingStep();
        return step >= 0 ? step % processor.pattern (processor.playingPattern()).stepsPerQuarter == 0 : processor.runIsOn();
    }, 13);

    addCustom (std::make_unique<Word> (status, [] { return juce::String ("RAND: make up a new rhythm in this pattern, over what is in it"); }, [this] { randomise(); }),
               print::box (202, 974, 278, 1010).toNearestInt());

    auto& group = key (2350, 933, LedButton::Look::keyBroad, 30);
    group.setHint ([this] { return "PATTERN GROUP: patterns I-1 to I-16 or II-1 to II-16. The original's 20 rhythms are I-13 to II-16. Now " + describePattern(); }, &status);
    group.onDown = [this] (bool) { arm (Armed::nothing); setChoice ("pattern", (processor.selectedPattern() + 16) % numPatterns); };
    const auto one = print::spot (2298, 849), two = print::spot (2402, 849);
    lamp (one.x, one.y, startLight, [this] { return processor.selectedPattern() < 16; }, 13);
    lamp (two.x, two.y, groupLight, [this] { return processor.selectedPattern() >= 16; }, 13);

    addCustom (std::make_unique<Word> (status, []
                                       { return juce::String ("SYNC: click, then a step key. 1 to 4: INT is the TEMPO knob, MIDI and USB follow the DAW, TRIG waits for SYNC IN. 5 to 8: SYNC IN's pulses"); },
                                       [this] { arm (armed == Armed::sync ? Armed::nothing : Armed::sync); }),
               print::box (2229, 974, 2305, 1010).toNearestInt());

    const auto at = print::spot (2350, keyRow);
    auto& tap = press ("btnTap", {}, at.x, at.y, LedButton::Look::keyBlock, colour::accent, 52);
    tap.setLook (LedButton::Look::keyBlock, 52).setBare().setRestColour (darkKey);
    tap.setHint ("TAP: plays the chosen instrument, and in PATTERN WRITE puts it in the pattern as it goes round", &status);
}

void MiniPopsEditor::addSteps()
{
    const auto slot = print::spot (350, 878);
    auto slide = std::make_unique<ScaleSwitch> (status, [this] (int place)
    {
        auto p = processor.pattern (processor.selectedPattern());
        p.stepsPerQuarter = scales[place].stepsPerQuarter;
        edit (p);
    });
    refreshScale = [this, shown = slide.get()] { shown->show (scaleIndex (processor.pattern (processor.selectedPattern()).stepsPerQuarter)); };
    addCustom (std::move (slide), juce::Rectangle<int> (30, 72).withCentre (slot));

    const auto key = [this] (float px) -> LedButton&
    {
        const auto c = print::spot (px, keyRow);
        return led ({}, c.x, c.y, LedButton::Look::keyTall, colour::accent, 52, 30).setBare().setRestColour (whiteKey);
    };
    const auto lastStep = [this] { arm (armed == Armed::lastStep ? Armed::nothing : Armed::lastStep); };
    const auto lastStepHint = [this] { return "LAST STEP: press FUNCTION, then the key the pattern should end on. Now " + describePattern(); };
    functionKey = &key (350);
    functionKey->setHint (lastStepHint, &status);
    functionKey->onDown = [lastStep] (bool) { lastStep(); };
    addCustom (std::make_unique<Word> (status, lastStepHint, lastStep), print::box (292, 1177, 440, 1207).toNearestInt());

    std::vector<juce::Point<int>> lights;
    std::vector<juce::Component*> bars;
    for (int i = 0; i < keysPerPage; ++i)
    {
        const float px = print::keyX (i);
        lights.push_back (print::spot (px, lampRow));
        auto& k = key (px);
        k.setHint ([this, i] { return stepHint (i); }, &status);
        k.onDown = [this, i] (bool) { stepPressed (i); };
        k.onWheel = [this] (int direction) { showPage (page - direction); };

        auto bar = std::make_unique<Word> (status, [this, i] { return barHint (i); }, [this, i] { barWordPressed (i); });
        bar->onPaint = [this, i] (juce::Graphics& g)
        {
            print::paintBarWord (g, i, i == page && processor.pattern (processor.selectedPattern()).length > keysPerPage);
        };
        bars.push_back (bar.get());
        addCustom (std::move (bar), print::barBox (i).toNearestInt().expanded (1));
    }
    refreshBars = [bars] { for (auto* b : bars) b->repaint(); };
    lightRow (std::move (lights), startLight, [this] { return stepLights(); }, 12);
}

void MiniPopsEditor::addSockets()
{
    static const auto bay = MiniPopsEngine::makePatchBay();
    const auto across = [] (int i) { return (double) print::x (1311.0f + 120.8f * (float) i); };
    const double down = print::y (240);
    patchBay (bay, { { "sync", false, across (0), down, true }, { "quijada", true, across (1), down, true }, { "guiro", true, across (2), down, true },
                     { "tambourine", true, across (3), down, true }, { "mix", true, across (4), down, true } }, false);
    setRoundJacks();
}

void MiniPopsEditor::arm (Armed next)
{
    armed = next;
    refresh();
}

void MiniPopsEditor::showPage (int wanted)
{
    const int pages = (processor.pattern (processor.selectedPattern()).length + keysPerPage - 1) / keysPerPage;
    page = juce::jlimit (0, armed == Armed::lastStep ? maxPages - 1 : pages - 1, wanted);
    refreshBars();
}

void MiniPopsEditor::edit (const omega::DrumPattern& p)
{
    processor.setPattern (processor.selectedPattern(), p);
    arm (Armed::nothing);
    showPage (page);
}

void MiniPopsEditor::randomise()
{
    const auto now = processor.pattern (processor.selectedPattern());
    edit (randomPattern ((std::uint32_t) juce::Random::getSystemRandom().nextInt(), now.length, now.stepsPerQuarter));
}

void MiniPopsEditor::stepPressed (int key)
{
    const int now = processor.selectedPattern(), step = page * keysPerPage + key;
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
            if (! isWriting())
                processor.setPattern (now / 16 * 16 + key, omega::DrumPattern());
            return arm (Armed::nothing);
        case Armed::nothing:
            break;
    }
    if (! isWriting())
        setChoice ("pattern", now / 16 * 16 + key);
    else if (step < p.length)
        processor.toggleStep (now, instrument(), step);
    refresh();
}

void MiniPopsEditor::barWordPressed (int key)
{
    const int now = processor.selectedPattern();
    if (key < maxPages)
        return showPage (key);
    if (key == 12)
        clipboard() = processor.pattern (now);
    else if (key == 13 && clipboard())
        edit (*clipboard());
    else if (key == 14)
        edit (omega::DrumPattern());
}

juce::String MiniPopsEditor::describePattern() const
{
    const int now = processor.selectedPattern();
    return processor.patternTitle (now) + ", " + juce::String (processor.pattern (now).length) + " steps";
}

juce::String MiniPopsEditor::stepHint (int key) const
{
    const auto n = juce::String (page * keysPerPage + key + 1);
    static const char* sync[] = { "INT: its own TEMPO knob", "MIDI: follow the DAW or a MIDI clock", "USB: the same as MIDI here", "TRIG: a step only when SYNC IN says so",
                                  "1PPS: SYNC IN has a pulse for every step", "2PPQ: SYNC IN has 2 pulses a quarter note", "24PPQ: SYNC IN has 24 pulses a quarter note", "48PPQ: SYNC IN has 48 pulses a quarter note" };
    if (armed == Armed::sync)
        return key < 8 ? juce::String (sync[key]) : juce::String ("SYNC: done");
    if (armed == Armed::lastStep)
        return "LAST STEP: end the pattern on step " + n;
    if (! isWriting())
    {
        const int which = processor.selectedPattern() / 16 * 16 + key;
        return (armed == Armed::clear ? "CLEAR: empty pattern " : "PATTERN ") + processor.patternTitle (which);
    }
    return "STEP " + n + " of " + describePattern() + ": click to put " + juce::String (instruments[(size_t) instrument()].name).toLowerCase() + " on it or take it off";
}

juce::String MiniPopsEditor::barHint (int key) const
{
    const int length = processor.pattern (processor.selectedPattern()).length;
    if (key < maxPages)
        return key * keysPerPage < length || armed == Armed::lastStep
                   ? "BAR " + juce::String (key + 1) + ": put steps " + juce::String (key * keysPerPage + 1) + " to " + juce::String ((key + 1) * keysPerPage) + " on the keys"
                   : "BAR " + juce::String (key + 1) + ": this pattern has " + juce::String (length) + " steps. FUNCTION, this, then a key makes it longer";
    switch (key)
    {
        case 12: return "CPY: remember " + describePattern();
        case 13: return clipboard() ? "PST: put the remembered pattern here, over " + describePattern() : juce::String ("PST: nothing has been copied yet");
        case 14: return "DEL: empty " + describePattern();
        default: return "For songs, which are not here yet";
    }
}

// The steps of the chosen instrument with the playing step blinking its light over them; or the pattern chosen; or the
// SYNC settings while they are being chosen.
std::uint32_t MiniPopsEditor::stepLights() const
{
    if (armed == Armed::sync)
        return 1u << choiceOf ("sync") | 1u << (numSyncSources + choiceOf ("syncRate"));
    const int now = processor.selectedPattern(), playing = processor.playingStep();
    if (! isWriting() && armed != Armed::lastStep)
        return 1u << (now % 16);
    const auto p = processor.pattern (now);
    if (armed == Armed::lastStep)
        return (p.length - 1) / keysPerPage == page ? 1u << ((p.length - 1) % keysPerPage) : 0u;
    const auto inside = p.length >= 64 ? ~std::uint64_t { 0 } : (std::uint64_t { 1 } << p.length) - 1;
    auto bits = (std::uint32_t) ((stepsOf (p, instrument()) & inside) >> (page * keysPerPage)) & 0xffffu;
    if (playing >= 0 && processor.playingPattern() == now && playing / keysPerPage == page)
        bits ^= 1u << (playing % keysPerPage);
    return bits;
}

void MiniPopsEditor::refresh()
{
    clearKey->setLit (armed == Armed::clear);
    functionKey->setLit (armed == Armed::lastStep);
    refreshScale();
    const int length = processor.pattern (processor.selectedPattern()).length;
    if (armed != Armed::lastStep)
        page = juce::jlimit (0, (length - 1) / keysPerPage, page);
    if (const auto now = std::pair { page, length > keysPerPage }; now != shownBar)
    {
        shownBar = now;
        refreshBars();
    }
}
} // namespace omega::minipops7
