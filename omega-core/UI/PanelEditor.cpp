#include "UI/PanelEditor.h"
#include "Plugin/ProcessorBase.h"

namespace omega::ui
{
namespace
{
struct Printed { juce::String text; int x, y; float size; bool bold; int align = 0; }; // align: -1 ends at x, 0 centred on x, +1 starts at x
struct Line { float x1, y1, x2, y2, thickness; };

// A row of round lights driven by a word the processor publishes.
class LightRow : public juce::Component, private juce::Timer
{
public:
    LightRow (std::vector<juce::Point<int>> centres, juce::Colour litColour, std::function<std::uint32_t()> bits, int diameter)
        : points (std::move (centres)), colour (litColour), word (std::move (bits)), size (diameter)
    {
        setInterceptsMouseClicks (false, false);
        shown = word();
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        const float r = (float) size * 0.5f;
        for (size_t i = 0; i < points.size(); ++i)
        {
            const bool on = (shown >> i) & 1u;
            const auto c = (points[i] - getPosition()).toFloat();
            if (on)
            {
                g.setColour (colour.withAlpha (0.28f));
                g.fillEllipse (c.x - r * 1.7f, c.y - r * 1.7f, r * 3.4f, r * 3.4f);
            }
            g.setColour (juce::Colours::black);
            g.fillEllipse (c.x - r - 1.0f, c.y - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);
            g.setColour (on ? colour : colour::bitOff.darker (0.5f));
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            if (on)
            {
                g.setColour (juce::Colours::white.withAlpha (0.45f));
                g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.65f, r * 0.7f, r * 0.55f);
            }
        }
    }

private:
    void timerCallback() override
    {
        const auto w = word();
        if (w != shown)
        {
            shown = w;
            repaint();
        }
    }

    std::vector<juce::Point<int>> points;
    juce::Colour colour;
    std::function<std::uint32_t()> word;
    int size;
    std::uint32_t shown = 0;
};
} // namespace

// The painted backdrop: the black panel between its walnut cheeks, and everything printed on it.
class PanelEditor::Content : public juce::Component
{
public:
    std::vector<Printed> labels;
    std::vector<Line> lines;
    std::vector<juce::Rectangle<int>> boxes;
    std::vector<std::pair<juce::String, juce::Point<int>>> hostJacks;
    std::function<void (juce::Graphics&)> extras;
    juce::String title, subtitleTop, subtitleBottom;
    int titleX = 165, titleY = 584, markX = 650;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour::window);
        paintPanel (g);
        paintWood (g);
        paintScrews (g);

        g.setColour (colour::text);
        for (const auto& l : lines)
            g.drawLine (l.x1, l.y1, l.x2, l.y2, l.thickness);
        for (const auto& b : boxes)
            g.drawRect (b, 1);
        for (const auto& l : labels)
        {
            g.setFont (panelFont (l.size, l.bold));
            if (l.align < 0)
                g.drawText (l.text, l.x - 180, l.y - 8, 180, 16, juce::Justification::centredRight, false);
            else if (l.align > 0)
                g.drawText (l.text, l.x, l.y - 8, 180, 16, juce::Justification::centredLeft, false);
            else
                g.drawText (l.text, l.x - 90, l.y - 8, 180, 16, juce::Justification::centred, false);
        }
        for (const auto& j : hostJacks)
            paintHostJack (g, j.first, j.second);
        if (extras)
            extras (g);
        paintTitle (g);

        // Top right: which build this is, so a test build can be told from the one before.
        g.setColour (colour::textDim);
        g.setFont (panelFont (10.5f, false));
        g.drawText (omega::EditorBase::versionText(), referenceWidth - cheek - 420, 3, 410, 14, juce::Justification::centredRight, false);
    }

private:
    void paintPanel (juce::Graphics& g) const
    {
        const juce::Rectangle<float> body ((float) cheek, 0.0f, (float) (referenceWidth - 2 * cheek), 640.0f);
        g.setGradientFill (juce::ColourGradient (colour::panelTop, 0.0f, 0.0f, colour::panelBottom, 0.0f, 640.0f, false));
        g.fillRect (body);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawRect (body, 1.0f);
    }

    void paintWood (juce::Graphics& g) const
    {
        juce::Random grain (7);
        for (const int x : { 0, referenceWidth - cheek })
        {
            const juce::Rectangle<float> r ((float) x, 0.0f, (float) cheek, 640.0f);
            g.setGradientFill (juce::ColourGradient (colour::woodLight, r.getX(), 0.0f, colour::woodDark, r.getRight(), 0.0f, false));
            g.fillRect (r);
            for (int i = 0; i < 16; ++i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.10f + grain.nextFloat() * 0.12f));
                const float gx = r.getX() + 1.0f + grain.nextFloat() * (r.getWidth() - 2.0f);
                g.drawLine (gx, 0.0f, gx + (grain.nextFloat() - 0.5f) * 4.0f, 640.0f, 0.6f + grain.nextFloat());
            }
        }
    }

    void paintScrews (juce::Graphics& g) const
    {
        for (const auto p : { juce::Point<int> (44, 14), { referenceWidth - 44, 14 }, { 44, 626 }, { referenceWidth - 44, 626 } })
        {
            g.setColour (juce::Colour (0xff050506));
            g.fillEllipse ((float) p.x - 8.0f, (float) p.y - 8.0f, 16.0f, 16.0f);
            g.setColour (juce::Colour (0xff3a3b3f));
            g.drawEllipse ((float) p.x - 8.0f, (float) p.y - 8.0f, 16.0f, 16.0f, 1.2f);
            g.setColour (juce::Colour (0xff1c1c1e));
            g.drawLine ((float) p.x - 4.0f, (float) p.y, (float) p.x + 4.0f, (float) p.y, 2.0f);
            g.drawLine ((float) p.x, (float) p.y - 4.0f, (float) p.x, (float) p.y + 4.0f, 2.0f);
        }
    }

    static void paintHostJack (juce::Graphics& g, const juce::String& text, juce::Point<int> p)
    {
        g.setColour (colour::text);
        g.setFont (panelFont (10.0f));
        g.drawText (text, p.x - 70, p.y - 39, 140, 16, juce::Justification::centred, false);
        const juce::Point<float> c ((float) p.x, (float) p.y);
        juce::Path hex;
        hex.addPolygon (c, 6, 15.0f, juce::MathConstants<float>::pi / 6.0f);
        g.setGradientFill (juce::ColourGradient (colour::jackNut, c.x - 15.0f, c.y - 15.0f, colour::jackNutDark, c.x + 15.0f, c.y + 15.0f, false));
        g.fillPath (hex);
        g.setColour (colour::jackHole);
        g.fillEllipse (c.x - 7.5f, c.y - 7.5f, 15.0f, 15.0f);
        g.setColour (colour::textDim.withAlpha (0.8f));
        g.setFont (panelFont (8.5f, false));
        g.drawText ("host", p.x - 70, p.y + 16, 140, 16, juce::Justification::centred, false);
    }

    void paintTitle (juce::Graphics& g) const
    {
        g.setColour (colour::text);
        g.setFont (panelFont (24.0f));
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (panelFont (24.0f), title, 0.0f, 0.0f);
        const int titleWidth = juce::roundToInt (glyphs.getBoundingBox (0, -1, true).getWidth()) + 6;
        g.drawText (title, titleX, titleY, titleWidth, 28, juce::Justification::centredLeft, false);
        const float ruleX = (float) (titleX + titleWidth + 8);
        g.drawLine (ruleX, (float) titleY + 2.0f, ruleX, (float) titleY + 26.0f, 1.4f);
        g.setFont (panelFont (11.0f));
        g.drawText (subtitleTop, (int) ruleX + 12, titleY, 240, 14, juce::Justification::centredLeft, false);
        g.drawText (subtitleBottom, (int) ruleX + 12, titleY + 14, 240, 14, juce::Justification::centredLeft, false);

        // The maker's mark: plain lowercase, not the original maker's logo.
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 40.0f, juce::Font::plain)));
        g.drawText ("omega", markX - 100, titleY - 8, 200, 46, juce::Justification::centred, false);
    }
};

PanelEditor::PanelEditor (omega::ProcessorBase& p, const juce::String& title, const juce::String& top, const juce::String& bottom)
    : EditorBase (p), base (p), content (std::make_unique<Content>())
{
    setLookAndFeel (&lookAndFeel);
    content->title = title;
    content->subtitleTop = top;
    content->subtitleBottom = bottom;
    content->setSize (referenceWidth, referenceHeight);
    addAndMakeVisible (*content);
}

PanelEditor::~PanelEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PanelEditor::resized()
{
    const float s = (float) getWidth() / (float) referenceWidth;
    content->setBounds (0, 0, referenceWidth, referenceHeight);
    content->setTransform (juce::AffineTransform::scale (s));
}

void PanelEditor::setPictureMapping (double s, double ox, double oy, double offX, double offY)
{
    scale = s;
    originX = ox;
    originY = oy;
    offsetX = offX;
    offsetY = offY;
}

void PanelEditor::setTitlePosition (int x, int y, int markX)
{
    content->titleX = x;
    content->titleY = y;
    content->markX = markX;
}

void PanelEditor::printLabel (const juce::String& text, int x, int y, float size, bool bold)
{
    content->labels.push_back ({ text, x, y, size, bold });
}

void PanelEditor::printLine (double x1, double y1, double x2, double y2, float thickness)
{
    content->lines.push_back ({ (float) x1, (float) y1, (float) x2, (float) y2, thickness });
}

void PanelEditor::printBox (juce::Rectangle<int> area, float)
{
    content->boxes.push_back (area);
}

void PanelEditor::printEnds (int x, int y, int diameter, const juce::String& left, const juce::String& right, bool top)
{
    const int d = (int) std::lround (diameter * 1.22);   // the knob as drawn, ring included
    const int dy = top ? -d / 2 + 2 : d / 2 - 6;
    const int dx = (int) (d * 0.42);
    printLegend (left, x - dx - (left.length() > 3 ? 8 : 0), y + dy, 9.0f);
    printLegend (right, x + dx + (right.length() > 3 ? 8 : 0), y + dy, 9.0f);
}

void PanelEditor::choiceLamps (const juce::String& id, int x, int y, const juce::StringArray& names, const juce::String& hint,
                               int firstChoice, int width, int rowHeight)
{
    auto set = std::make_unique<ChoiceLamps> (status, names, rowHeight);
    set->setBounds (x, y, width, rowHeight * names.size());
    set->setHint (hint);
    set->onPick = [this, id, firstChoice] (int row) { setChoice (id, firstChoice + row); };
    auto* raw = set.get();
    watch (id, [raw, firstChoice] (float v) { raw->setSelected ((int) std::lround (v) - firstChoice); });
    content->addAndMakeVisible (*set);
    choiceLampSets.push_back (std::move (set));
}

void PanelEditor::printHostJack (const juce::String& text, int x, int y)
{
    content->hostJacks.push_back ({ text, { x, y } });
}

void PanelEditor::paintExtras (std::function<void (juce::Graphics&)> painter)
{
    content->extras = std::move (painter);
}

juce::AudioProcessorValueTreeState& PanelEditor::state() { return base.getState(); }

juce::RangedAudioParameter* PanelEditor::parameter (const juce::String& id) const
{
    auto* p = base.getState().getParameter (id);
    jassert (p != nullptr);
    return p;
}

int PanelEditor::choiceOf (const juce::String& id) const
{
    auto* p = parameter (id);
    return (int) std::lround (p->convertFrom0to1 (p->getValue()));
}

void PanelEditor::setChoice (const juce::String& id, int choice)
{
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
    p->endChangeGesture();
}

void PanelEditor::watch (const juce::String& id, std::function<void (float)> onChange)
{
    watchers.push_back (std::make_unique<juce::ParameterAttachment> (*parameter (id), std::move (onChange)));
    watchers.back()->sendInitialUpdate();
}

void PanelEditor::knob (const juce::String& id, const juce::String& label, int x, int y, int diameter, int labelDx, int labelDy)
{
    // A product states a knob's size as its body in the manual's picture; the tick ring round it adds a fifth.
    diameter = (int) std::lround (diameter * 1.22);
    auto k = std::make_unique<PanelKnob> (state(), id, status);
    k->setBounds (PanelKnob::boundsFor ({ x, y }, diameter));
    content->addAndMakeVisible (*k);
    knobs.push_back (std::move (k));
    if (label.isNotEmpty())
        printLabel (label, x + labelDx, y - diameter / 2 - 10 + labelDy, diameter >= 80 ? 13.0f : 11.0f);
}

LedButton& PanelEditor::led (const juce::String& label, int x, int y, LedButton::Look look, juce::Colour colour, int diameter, int width, bool readout)
{
    auto b = std::make_unique<LedButton> (label, colour, look, diameter);
    b->setBounds (x - width / 2, y - LedButton::labelSpace - diameter / 2 - 1, width,
                  LedButton::labelSpace + diameter + 2 + (readout ? LedButton::readoutSpace : 0));
    b->setHint (label, &status);
    content->addAndMakeVisible (*b);
    leds.push_back (std::move (b));
    return *leds.back();
}

LedButton& PanelEditor::toggle (const juce::String& id, const juce::String& label, int x, int y, int width, juce::Colour c)
{
    auto& b = led (label, x, y, LedButton::Look::black, c, 20, width);
    b.setHint (parameter (id)->getName (60) + ": click to switch", &status);
    b.onDown = [this, id] (bool) { setChoice (id, choiceOf (id) == 0 ? 1 : 0); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
    return b;
}

LedButton& PanelEditor::hold (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look look,
                              juce::Colour c, int diameter)
{
    auto& b = led (label, x, y, look, c, diameter, look == LedButton::Look::pad ? 70 : 54);
    b.setHint (label + ": held while pressed", &status);
    auto* p = parameter (id);
    b.onDown = [p] (bool) { p->beginChangeGesture(); p->setValueNotifyingHost (1.0f); };
    b.onUp = [p] { p->setValueNotifyingHost (0.0f); p->endChangeGesture(); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
    return b;
}

LedButton& PanelEditor::press (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look look,
                               juce::Colour c, int diameter, int width, bool readout)
{
    pulses.push_back (std::make_unique<ButtonPulse> (state(), id));
    auto* pulse = pulses.back().get();
    auto& b = led (label, x, y, look, c, diameter, width, readout);
    b.setHint (label + ": press", &status);
    b.onDown = [pulse] (bool) { pulse->fire(); };
    return b;
}

LedButton& PanelEditor::pressPair (const juce::String& upId, const juce::String& downId, const juce::String& label, int x, int y, int width)
{
    pulses.push_back (std::make_unique<ButtonPulse> (state(), upId));
    auto* up = pulses.back().get();
    pulses.push_back (std::make_unique<ButtonPulse> (state(), downId));
    auto* down = pulses.back().get();
    auto& b = led (label, x, y, LedButton::Look::black, colour::accent, 20, width, true);
    b.setHint (label + ": click for up, right-click, shift-click or scroll down for down", &status);
    b.onDown = [up, down] (bool secondary) { (secondary ? down : up)->fire(); };
    b.onWheel = [up, down] (int direction) { (direction > 0 ? up : down)->fire(); };
    return b;
}

LedButton& PanelEditor::cycle (const juce::String& id, const juce::String& label, int x, int y, int width, bool lightWhenNotFirst)
{
    auto& b = led (label, x, y, LedButton::Look::black, colour::accent, 20, width, true);
    b.setHint (label + ": click or scroll for the next, right-click or shift-click for the previous", &status);
    const int count = (int) parameter (id)->getNumSteps();
    const auto step = [this, id, count] (int direction) { setChoice (id, (choiceOf (id) + direction + count) % count); };
    b.onDown = [step] (bool secondary) { step (secondary ? -1 : 1); };
    b.onWheel = step;
    watch (id, [this, id, &b, lightWhenNotFirst] (float v)
    {
        b.setReadout (parameter (id)->getCurrentValueAsText());
        b.setLit (! lightWhenNotFirst || (int) std::lround (v) != 0);
    });
    return b;
}

void PanelEditor::selector (const juce::String& id, int x, int y, std::vector<int> choiceAtPosition, const juce::StringArray& names,
                            Side side, const juce::String& hint)
{
    const int positions = (int) choiceAtPosition.size();
    jassert (names.size() == positions);

    // Each name at its position's height: top, (middle,) bottom, a pitch apart either side of the centre.
    const auto pitch = (int) size::switchPitch;
    const int nameDx = side == Side::left ? -size::switchLegendGap : size::switchLegendGap;
    int widest = 0;
    for (int p = 0; p < positions; ++p)
    {
        if (names[p].isEmpty())
            continue;
        const int dy = positions == 3 ? (p - 1) * pitch : (p == 0 ? -pitch : pitch);
        content->labels.push_back ({ names[p], x + nameDx, y + dy, size::switchLegendFont, false, side == Side::left ? -1 : 1 });
        widest = std::max (widest, (int) std::ceil (juce::GlyphArrangement::getStringWidth (panelFont (size::switchLegendFont, false), names[p])));
    }

    // The target: the switch (with its shadow) and its names, three pitches tall and centred on the
    // switch so each position's share of the height holds its name.
    const int body = (int) std::ceil (size::switchNutRadius + size::shadowDx) + 1;
    const int nameReach = widest > 0 ? size::switchLegendGap + widest : body;
    const int left = side == Side::left ? x - nameReach : x - body;
    const int right = side == Side::left ? x + body : x + nameReach;

    auto sw = std::make_unique<ThreeWaySwitch> (status, positions);
    sw->setBounds (left, y - 3 * pitch / 2, right - left, 3 * pitch);
    sw->setSwitchX (x - left);
    // The status bar names the switch and its value first, so the hint keeps only the explanation.
    sw->setHint (hint.contains (": ") ? hint.fromFirstOccurrenceOf (": ", false, false) : hint);
    if (auto* p = parameter (id))
        sw->setDescription ([p] { return p->getName (64).toUpperCase() + ":  " + p->getCurrentValueAsText(); });
    sw->onChange = [this, id, choiceAtPosition] (int position) { setChoice (id, choiceAtPosition[(size_t) position]); };
    auto* raw = sw.get();
    watch (id, [raw, choiceAtPosition] (float v)
    {
        for (size_t position = 0; position < choiceAtPosition.size(); ++position)
            if (choiceAtPosition[position] == (int) std::lround (v))
                raw->setPosition ((int) position);
    });
    content->addAndMakeVisible (*sw);
    switches.push_back (std::move (sw));
}

IndicatorLight& PanelEditor::lamp (int x, int y, juce::Colour c, std::function<bool()> isLit, int diameter)
{
    auto l = std::make_unique<IndicatorLight> (c);
    l->setBounds (x - diameter / 2, y - diameter / 2, diameter, diameter);
    content->addAndMakeVisible (*l);
    lamps.push_back (std::move (l));
    lampStates.push_back (std::move (isLit));
    return *lamps.back();
}

void PanelEditor::lightRow (std::vector<juce::Point<int>> centres, juce::Colour c, std::function<std::uint32_t()> bits, int diameter)
{
    juce::Rectangle<int> area;
    for (auto p : centres)
        area = area.getUnion (juce::Rectangle<int> (p.x - diameter, p.y - diameter, 2 * diameter, 2 * diameter));
    auto row = std::make_unique<LightRow> (std::move (centres), c, std::move (bits), diameter);
    row->setBounds (area);
    content->addAndMakeVisible (*row);
    lightRows.push_back (std::move (row));
}

void PanelEditor::patchBay (const PatchBay& layout, std::initializer_list<JackPlace> jacks)
{
    if (patchPanel == nullptr)
    {
        patchPanel = std::make_unique<PatchPanel> (state(), layout, "cable.", status);
        patchPanel->setBounds (0, 0, referenceWidth, referenceHeight);
    }
    for (const auto& j : jacks)
    {
        const juce::Point<int> centre = j.referencePixels ? juce::Point<int> ((int) std::lround (j.x), (int) std::lround (j.y))
                                                           : juce::Point<int> (X (j.x), Y (j.y));
        const int index = j.output ? layout.findOutput (j.id) : layout.findInput (j.id);
        jassert (index >= 0);
        if (index < 0)
            continue;
        if (j.output)
            patchPanel->placeOutput (index, centre);
        else
            patchPanel->placeInput (index, centre);
        bayBounds = bayBounds.isEmpty() ? juce::Rectangle<int> (centre.x, centre.y, 1, 1) : bayBounds.getUnion (juce::Rectangle<int> (centre.x, centre.y, 1, 1));
    }

    // The header over the columns: the original's IN / OUT, with OUT boxed.
    const int middle = bayBounds.getCentreX();
    const int headerY = bayBounds.getY() - 54;
    printLabel ("IN /", middle - 20, headerY, 12.0f);
    printBox ({ middle + 4, headerY - 9, 42, 18 });
    printLabel ("OUT", middle + 25, headerY, 12.0f);
}

void PanelEditor::timerCallback()
{
    for (size_t i = 0; i < lamps.size(); ++i)
        lamps[i]->setLit (lampStates[i]());
    if (onTimer)
        onTimer();
}

void PanelEditor::finish (int presetBarX, int presetBarWidth)
{
    if (patchPanel != nullptr)
        content->addAndMakeVisible (*patchPanel);

    status.setBounds (12, 642, referenceWidth - 24, size::statusHeight);
    content->addAndMakeVisible (status);

    presetBar = std::make_unique<PresetBar> (base.getPresets(), status);
    presetBar->setBounds (presetBarX, 7, presetBarWidth, 26);
    content->addAndMakeVisible (*presetBar);

    setResizable (true, false);
    getConstrainer()->setFixedAspectRatio ((double) referenceWidth / (double) referenceHeight);
    setResizeLimits (referenceWidth / 2, referenceHeight / 2, referenceWidth * 2, referenceHeight * 2);
    setSize (referenceWidth * 4 / 5, referenceHeight * 4 / 5);

    checkNothingOverlaps();
    startTimerHz (20);
}

void PanelEditor::checkNothingOverlaps()
{
    // Controls must never overlap (owner's rule). The result is kept so the preview program can print
    // it; a debug build also fails loudly.
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> boxes;
    for (const auto& k : knobs) boxes.push_back ({ k->getBounds(), "knob" });
    for (const auto& l : leds) boxes.push_back ({ l->getBounds(), "button" });
    for (const auto& w : switches) boxes.push_back ({ w->getBounds(), "switch" });
    for (const auto& r : lightRows) boxes.push_back ({ r->getBounds(), "lights" });
    for (const auto& c : choiceLampSets) boxes.push_back ({ c->getBounds(), "lamps" });
    for (const auto& l : lamps) boxes.push_back ({ l->getBounds(), "lamp" });
    for (size_t i = 0; i < boxes.size(); ++i)
        for (size_t j = i + 1; j < boxes.size(); ++j)
            if (boxes[i].first.intersects (boxes[j].first))
                overlapReport.add (boxes[i].second + " " + boxes[i].first.toString() + " overlaps " + boxes[j].second + " " + boxes[j].first.toString());
}
} // namespace omega::ui
