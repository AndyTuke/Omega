#include "UI/Ab16Print.h"

namespace omega::ab16
{
using namespace omega::ui;

namespace
{
const juce::Colour white (0xffdfe8e4), blue (0xff97a5b8), paper (0xff17191b); // blue: what the keys do with FUNCTION
constexpr float label = 11.5f;

using Points = std::initializer_list<juce::Point<float>>;

void stroke (juce::Graphics& g, juce::Point<float> c, Points points, float thick = 2.0f)
{
    juce::Path line;
    line.startNewSubPath (c + *points.begin());
    for (const auto& q : points)
        line.lineTo (c + q);
    g.strokePath (line, juce::PathStrokeType (thick, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
}

void head (juce::Graphics& g, juce::Point<float> tip, float way)
{
    juce::Path p;
    p.addTriangle (tip, tip.translated (-8.0f * way, -4.2f), tip.translated (-8.0f * way, 4.2f));
    g.fillPath (p);
}

void arrow (juce::Graphics& g, juce::Point<float> c, float half, bool bothWays = false)
{
    stroke (g, c, { { bothWays ? -half + 6 : -half, 0 }, { half - 6, 0 } });
    head (g, c.translated (half, 0), 1.0f);
    if (bothWays)
        head (g, c.translated (-half, 0), -1.0f);
}

void usbSign (juce::Graphics& g, juce::Point<float> c)
{
    stroke (g, c, { { -18, 0 }, { 17, 0 } });
    head (g, c.translated (24, 0), 1.0f);
    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (c.translated (-19.0f, 0.0f)));
    stroke (g, c, { { -10, 0 }, { -3, -7 }, { 8, -7 } }, 1.7f);
    g.fillRect (juce::Rectangle<float> (6.0f, 6.0f).withCentre (c.translated (11.0f, -7.0f)));
    stroke (g, c, { { -5, 0 }, { 1, 7 }, { 4, 7 } }, 1.7f);
    g.fillEllipse (juce::Rectangle<float> (6.5f, 6.5f).withCentre (c.translated (7.0f, 7.0f)));
}

void powerSign (juce::Graphics& g, juce::Point<float> c)
{
    juce::Path ring;
    ring.addCentredArc (c.x, c.y, 11.0f, 11.0f, 0.0f, 0.65f, juce::MathConstants<float>::twoPi - 0.65f, true);
    g.strokePath (ring, juce::PathStrokeType (2.4f));
    stroke (g, c, { { 0, -14 }, { 0, 0 } }, 2.4f);
}

void batterySign (juce::Graphics& g, juce::Point<float> c) // a sun and a battery
{
    const auto sun = c.translated (-23.0f, 0.0f);
    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (sun));
    for (int i = 0; i < 8; ++i)
    {
        const float a = juce::MathConstants<float>::pi * (float) i / 4.0f;
        const juce::Point<float> way (std::cos (a), std::sin (a));
        g.drawLine ({ sun + way * 6.3f, sun + way * 10.0f }, 1.7f);
    }
    g.fillRect (juce::Rectangle<float> (4.0f, 6.0f).withCentre (c.translated (-7.0f, 0.0f)));
    g.drawRect (juce::Rectangle<float> (32.0f, 15.0f).withCentre (c.translated (11.0f, 0.0f)), 1.8f);
    juce::Path charge;
    charge.addQuadrilateral (12.0f, 4.5f, 18.0f, -4.5f, 24.5f, -4.5f, 24.5f, 4.5f);
    g.fillPath (charge, juce::AffineTransform::translation (c));
}
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title, const juce::String& subtitle)
{
    using namespace place;
    const PanelPrinter p (g, picture, white);
    const auto say = [&p] (const juce::String& text, float x, float y, juce::Colour c = white, float size = label, int align = 0) { p.say (text, x, y, size, Face::heavy, c, align); };
    const auto at = [&p] (float x, float y) { return p.map.at (x, y); };

    // ---- The eight ways through, round their dial
    g.setColour (white);
    stroke (g, at (71, 296), { { -15, 7 }, { -13, -7 }, { -9, 7 }, { -6, -7 }, { -2, 7 }, { 1, -7 }, { 5, 7 }, { 7, -7 }, { 9, 7 }, { 17, 7 } }, 1.9f);
    head (g, at (71, 296).translated (25, 7), 1.0f);
    stroke (g, at (79, 237), { { -17, -8 }, { 10, -8 }, { -15, 7 }, { 9, 7 } });
    head (g, at (79, 237).translated (17, 7), 1.0f);
    for (const float y : { 188.0f, 201.0f })
        arrow (g, at (109, y), 18.0f, true);
    for (const float y : { 160.0f, 172.0f })
        arrow (g, at (160, y), 16.0f);
    for (const float y : { 160.0f, 172.0f })
        arrow (g, at (205, y), 10.0f);
    say ("CV", 218, 159, white, label, 1);
    say ("DUTY", 218, 178, white, label, 1);
    for (const float y : { 190.0f, 202.5f })
        arrow (g, at (266, y), 10.0f);
    say ("CV", 279, 186, white, label, 1);
    say ("SLIDE", 280, 206, white, label, 1);
    say ("CV", 279, 235, white, label, 1);
    say ("DUTY", 279, 255, white, label, 1);
    say ("RANDOM", 325, 245, white, label, 1);
    say ("RANDOM", 277, 297, white, label, 1);
    say ("SEQUENCER MODE", 186, 369, white, 13.5f);
    g.setColour (white);
    usbSign (g, at (333, 163));
    powerSign (g, at (columns[0], 284));

    // ---- Beside the rows
    int lamp = 0;
    for (const auto* text : { "GATE ON/OFF", "ACTIVE STEP", "SLIDE", "STEP JUMP" })
        say (text, 92, lampY + lampStep * (float) lamp++, white, 10.6f, 1);
    say ("MODE", second, 480);
    say ("CLEAR", second, 500, blue);
    say ("SPEED", left - 2, 602, white, 10.5f);
    say ("DUTY", second - 1, 602, white, 10.5f);
    g.setColour (white);
    {
        const auto c = at (left, 689);
        juce::Path play;
        play.addTriangle (c.translated (-24, -9), c.translated (-24, 9), c.translated (-6, 0));
        g.fillPath (play);
        stroke (g, c, { { -7, 13 }, { 5, -13 } }, 2.4f);
        g.fillRect (juce::Rectangle<float> (17.0f, 17.0f).withCentre (c.translated (16.0f, 0.0f)));
    }
    p.solid (210, 677, 305, 699, 0.0f, blue);
    say ("FUNCTION", 257.5f, 688, paper, 12.5f);
    g.setColour (blue);
    batterySign (g, at (276, 712));
    p.line ({ { 312, 438 }, { 377, 438 } }, white, 2.2f);
    p.line ({ { 337.5f, 438 }, { 337.5f, 640 }, { 377, 640 } }, white, 2.2f);

    // ---- The rows
    say ("A", 369, 354, white, 32.0f);
    say ("B", 369, 558, white, 32.0f);
    for (int i = 0; i < stepCount + 2; ++i) // and SPEED and DUTY
    {
        const auto c = i < stepCount ? at (columns[i % numColumns], knobRows[i / numColumns]) : at (i == stepCount ? left - 1.0f : second - 1.0f, knobRows[1]);
        p.marks (c, -150.0f, 150.0f, 11, 35.0f, 43.5f, 2.0f);
    }
    for (int row = 0; row < numRows; ++row)
    {
        const float y = row == 0 ? 483.0f : 684.0f, middle = y + 20.0f;
        const juce::String cv = row == 0 ? "CV A " : "CV B ";
        static constexpr const char* names[numColumns] = { "TRANSPOSE", "1V", "2V", "5V", "LINEAR", "MINOR", "MAJOR", "CHROMA" };
        for (int i = 0; i < numColumns; ++i)
            say (names[i], columns[i] + (i == 0 ? 1.0f : 0.0f), y, blue);
        const auto rule = [&] (int from, float gap, float gapAfter) { p.line ({ { columns[from] + gap, y }, { columns[from + 1] - gapAfter, y } }, blue, 2.0f); };
        rule (1, 18, 18);
        rule (2, 18, 18);
        rule (4, 38, 36);
        rule (5, 36, 36);
        rule (6, 36, 42);
        say (cv + "RANGE", columns[2], middle, blue);
        say (cv + "BEHAVIOR", 1181, middle, blue);
    }

    // ---- The sockets and the name
    constexpr float names = 285.0f, size = 12.5f;
    say ("MIDI IN", 568, names, white, size);
    say ("MIDI OUT", 690, names, white, size);
    say ("CV - A OUT - GATE", 0.5f * (jacks[2] + jacks[3]), names, white, size);
    say ("CV - B OUT - GATE", 0.5f * (jacks[4] + jacks[5]), names, white, size);
    say ("IN - SYNC - OUT", 0.5f * (jacks[6] + jacks[7]), names, white, size);
    p.mark (1352, 206);
    p.say (title, 1299, 256, 28.0f, Face::heavy, white, 1);
    p.say (subtitle, 1300, 287, 10.5f, Face::narrow, white, 1);
}

void drawPaleKey (juce::Graphics& g, juce::Point<float> centre, juce::Colour c)
{
    const auto face = juce::Rectangle<float> (69.0f, 32.0f).withCentre (centre);
    g.setGradientFill ({ c.brighter (0.06f), face.getX(), face.getY(), c.darker (0.10f), face.getRight(), face.getBottom(), false });
    g.fillRoundedRectangle (face, 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); // the gap round it
    g.drawRoundedRectangle (face, 1.5f, 1.0f);
}
} // namespace omega::ab16
