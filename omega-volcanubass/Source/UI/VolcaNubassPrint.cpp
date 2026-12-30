#include "UI/VolcaNubassPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcanubass
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xffe2e4e6), dark (0xff101113), red (0xffff5048), blue (0xff9db8ff);
constexpr float name = 15.5f, small = 13.5f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };
    const auto boxed = [&] (const char* text, float x, float y, float half) // what FUNC turns a knob or a button into
    {
        p.frame (x - half, y - 12, x + half, y + 12, 2.0f, ink, 1.2f);
        say (text, x, y, 14.5f);
    };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (127, 48);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 50);
    say ("MIDI IN", 1076, 50);
    say ("IN", 1238, 50);
    say ("SYNC", 1289, 50);
    say ("OUT", 1338, 50);
    p.line ({ { 1250, 50 }, { 1264, 50 } });
    p.line ({ { 1313, 50 }, { 1320, 50 } });
    say ("PHONES", 1437, 50);

    // The three groups of knobs
    say ("VACUUM TUBE OSCILLATOR", 245, 214);
    say ("PITCH", pitchX, 240);
    say ("SATURATION", saturationX, 240);
    say ("LEVEL", levelX, 240);
    p.heading ("SUB OSC", 310, 337, saturationX, levelX, name, Face::narrowBold, 1.4f, -10.0f);
    p.line ({ { 446, 250 }, { 446, 446 } }, ink, 2.0f);
    say ("VOLTAGE CONTROLLED FILTER", 793, 214);
    say ("CUTOFF", cutoffX, 240);
    say ("PEAK", peakX, 240);
    say ("ATTACK", 886, 240, name, ink, -1);
    boxed ("LFO RATE", 936, 240, 44);
    say ("DECAY", decayX, 240);
    say ("EG INT", 888, 364, name, ink, -1);
    boxed ("LFO INT", 932, 364, 38);
    say ("ACCENT", decayX, 364);
    p.line ({ { 1139, 250 }, { 1139, 446 } }, ink, 2.0f);
    say ("DRIVE", driveX, 240);
    say ("TEMPO", 1351, 240, name, ink, -1);
    boxed ("SWING", 1391, 240, 34);
    say ("VOLUME", volumeX, 240);
    say ("TONE", driveX, 364);
    const auto ends = [&] (float x, float y, juce::Colour c) // a mark at either end, and light under the clear ones
    {
        if (! c.isTransparent())
            art::glow (g, p.map.at (x, y), 28.0f, c.withAlpha (0.30f));
        p.marks (p.map.at (x, y), -145.0f, 145.0f, 2, 23.0f, 27.0f, 1.3f);
    };
    for (const float x : { pitchX, saturationX, levelX })
        ends (x, rows[0], blue);
    p.marks (p.map.at (pitchX, rows[0]), 0.0f, 90.0f, 2, 23.0f, 23.1f, 0.1f);
    for (const float y : rows)
        for (const float x : { attackX, decayX })
            ends (x, y, red);
    ends (tempoX, rows[0], red);
    for (const auto& [x, y] : { std::pair { driveX, rows[0] }, { volumeX, rows[0] }, { driveX, rows[1] } })
        ends (x, y, {});

    p.say (title, 78, 405, 30.0f, Face::wide, ink, 1);
    say ("VACUUM TUBE SYNTHESIZER", 78, 439, name, ink, 1);
    p.mark (1463, 402);

    // The buttons in their white frames, and what they do with FUNC, on the line that runs to it
    {
        const auto c = p.map.at (columns[0], 498);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (columns[1], 498), 6.0f, ink);
    }
    for (const float x : columns)
        p.frame (x - 38, buttonY - 30, x + 38, buttonY + 30, 4.0f, juce::Colour (0xffd9dce6), 3.0f);
    static constexpr const char* first[7] = { "", "", "STEP MODE", "TRANSPOSE", "ACCENTS", "SLIDES", "MEMORY" };
    static constexpr const char* second[7] = { "STEP JUMP", "STEP REC", "ACT. STEP", "RAND.", "RAND.", "RAND.", "WRITE" };
    static constexpr float half[7] = { 48, 43, 43, 28, 28, 28, 30 };
    for (int i = 0; i < 7; ++i)
    {
        say (first[i], columns[i], 498);
        say (second[i], columns[i], 591, small);
        p.line ({ { columns[i] + half[i], 591 }, { i < 6 ? columns[i + 1] - half[i + 1] : columns[7], 591 } }, ink, 1.3f);
    }
    p.line ({ { columns[7], 591 }, { columns[7], 579 } }, ink, 1.3f);
    boxed ("FUNC", columns[7], 498, 40);

    // What the keys do with FUNC
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "", "", "AMP", "PITCH", "CUTOFF", "ON/OFF", "ON/OFF", "<<", ">>", "ON/OFF", "CLEAR", "TRANSPOSE", "ACCENTS", "SLIDES", "ACT. STEP", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 811, small);
    say ("VTO WAVE", x (0), 833, small);
    say ("LFO WAVE", x (1), 833, small);
    say ("LFO SYNC", x (5), 833, small);
    say ("SUSTAIN", x (6), 833, small);
    const auto under = [&] (const char* text, int from, int to) { p.heading (text, 0.5f * (x (from) + x (to)), 833, x (from) - 38, x (to) + 38, small, Face::narrowBold, 1.2f); };
    under ("LFO TARGET", 2, 4);
    under ("SHIFT", 7, 8);
    under ("MOTION", 9, 10);
    under ("CLEAR", 11, 15);

    // Which wave each of the two is: the first with the lamp dark, in a filled box
    const auto wave = [&] (float cx, std::initializer_list<juce::Point<float>> points, juce::Colour c)
    {
        const auto at = p.map.at (cx, 807);
        juce::Path w;
        bool isFirst = true;
        for (const auto& q : points)
        {
            isFirst ? w.startNewSubPath (at + q) : w.lineTo (at + q);
            isFirst = false;
        }
        g.setColour (c);
        g.strokePath (w, juce::PathStrokeType (1.4f));
    };
    for (const int key : { 0, 1 })
    {
        p.solid (x (key) - 32, 795, x (key) - 1, 820, 0.0f, ink);
        if (key == 0)
            wave (x (key) - 16, { { -9, 5 }, { -6, 5 }, { -6, -5 }, { 6, 5 }, { 6, -5 }, { 9, -5 } }, dark);
        else
            wave (x (key) - 16, { { -9, 0 }, { -4, -5 }, { 4, 5 }, { 9, 0 } }, dark);
        wave (x (key) + 18, { { -9, 5 }, { -6, 5 }, { -6, -5 }, { 1, -5 }, { 1, 5 }, { 7, 5 }, { 7, -5 }, { 10, -5 } }, ink);
    }
    TouchKeyEditor::printPages (p, pages);
}

void TubeWindow::paint (juce::Graphics& g)
{
    using namespace place;
    // Measured on the picture, from the glass's own top left corner
    const float sx = (float) getWidth() / (tubeRight - tubeLeft), sy = (float) getHeight() / (tubeBottom - tubeTop);
    const auto at = [=] (float l, float t, float r, float b) { return juce::Rectangle<float>::leftTopRightBottom ((l - tubeLeft) * sx, (t - tubeTop) * sy, (r - tubeLeft) * sx, (b - tubeTop) * sy); };
    const auto whole = getLocalBounds().toFloat().reduced (1.0f);
    const float corner = 0.5f * whole.getHeight();
    juce::Path glass;
    glass.addRoundedRectangle (whole, corner);

    g.setColour (juce::Colour (0xff050507));
    g.fillPath (glass);
    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (glass);
    g.setGradientFill ({ juce::Colour (0xff3a3a44), 0.0f, whole.getY(), juce::Colour (0xff121219), 0.0f, whole.getBottom(), false });
    g.fillRoundedRectangle (whole.reduced (3.0f), corner);

    // The grids and anodes, lit blue
    const float strength = 0.8f + 0.2f * glow;
    const juce::Colour lit = juce::Colour (0xffa4aaff).interpolatedWith (juce::Colour (0xfff6f7ff), glow).withMultipliedBrightness (strength);
    const juce::Rectangle<float> parts[] = { at (520, 73, 539, 84), at (548, 73, 564, 85), at (548, 144, 562, 153), at (692, 75, 708, 87), at (661, 144, 682, 153), at (692, 145, 706, 153),
                                             at (602, 111, 621, 125), at (633, 111, 653, 125),
                                             at (585, 110, 592, 142), at (585, 134, 620, 142), at (662, 112, 669, 142), at (633, 134, 669, 142), at (717, 76, 735, 86), at (729, 76, 735, 147) };
    const auto halo = [&] (float x, float y, float radius, float alpha)
    {
        const auto c = at (x, y, x, y).getCentre();
        const float r = radius * sx;
        g.setGradientFill ({ juce::Colour (0xff3038ff).withAlpha (alpha), c.x, c.y, juce::Colour (0x003038ff), c.x + r, c.y, true });
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
    };
    halo (627, 118, 105.0f, 0.95f * strength);
    halo (560, 115, 70.0f, 0.8f * strength);
    halo (694, 115, 70.0f, 0.8f * strength);
    halo (732, 110, 45.0f, 0.7f * strength);
    g.setColour (lit);
    for (const auto& r : parts)
        g.fillRect (r);
    juce::Path wires; // round the two halves
    const auto left = at (551, 106, 575, 126), right = at (681, 108, 719, 128);
    wires.startNewSubPath (left.getTopLeft());
    wires.lineTo (left.getTopRight());
    wires.lineTo (left.getBottomRight());
    wires.lineTo (left.getBottomLeft());
    wires.addRectangle (right);
    wires.addRectangle (at (566, 126, 570, 132));
    wires.addRectangle (at (685, 128, 690, 134));
    g.strokePath (wires, juce::PathStrokeType (1.6f));
    g.setColour (juce::Colour (0xff1c4a3c));
    g.fillRect (right.reduced (2.5f));

    // The sky in the glass, and its rim
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.62f), 0.0f, whole.getY() + 6.0f, juce::Colours::white.withAlpha (0.05f), 0.0f, whole.getY() + 0.42f * whole.getHeight(), false });
    g.fillRoundedRectangle (whole.reduced (14.0f, 6.0f).withHeight (0.36f * whole.getHeight()), 0.18f * whole.getHeight());
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.0f), 0.0f, whole.getY() + 0.7f * whole.getHeight(), juce::Colours::white.withAlpha (0.12f), 0.0f, whole.getBottom(), false });
    g.fillRoundedRectangle (whole.reduced (3.0f), corner);
    g.setColour (juce::Colour (0xff0a0a0c));
    g.strokePath (glass, juce::PathStrokeType (6.0f));
    g.setGradientFill ({ juce::Colour (0xffb8b9c4), 0.0f, whole.getY(), juce::Colour (0xff2a2b36), 0.0f, whole.getBottom(), false });
    juce::Path rim;
    rim.addRoundedRectangle (whole.reduced (2.6f), corner);
    g.strokePath (rim, juce::PathStrokeType (1.1f));
}
} // namespace omega::volcanubass
