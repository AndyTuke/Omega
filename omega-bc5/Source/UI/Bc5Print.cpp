#include "UI/Bc5Print.h"

namespace omega::bc5
{
using namespace omega::ui;

namespace
{
const juce::Colour white (0xfff2f2f3), silver (0xffc9cad0), red (0xffe23b5e), keyInk (0xff17171a);
constexpr float name = 17.0f, small = 15.0f;

void mutedSpeaker (juce::Graphics& g, juce::Point<float> c, juce::Colour colour)
{
    juce::Path horn;
    horn.addRectangle (-7.0f, -2.0f, 3.0f, 4.0f);
    horn.addTriangle (-6.0f, 0.0f, 0.0f, -5.0f, 0.0f, 5.0f);
    g.setColour (colour);
    g.fillPath (horn, juce::AffineTransform::translation (c));
    g.drawLine ({ c.translated (2.5f, -2.5f), c.translated (7.0f, 2.5f) }, 1.3f);
    g.drawLine ({ c.translated (2.5f, 2.5f), c.translated (7.0f, -2.5f) }, 1.3f);
}

void clockFace (juce::Graphics& g, juce::Point<float> c, juce::Colour colour)
{
    g.setColour (colour);
    g.drawEllipse (juce::Rectangle<float> (9.5f, 9.5f).withCentre (c), 1.2f);
    g.drawLine ({ c, c.translated (0.0f, -3.4f) }, 1.1f);
    g.drawLine ({ c, c.translated (2.8f, 0.0f) }, 1.1f);
}

void fiveHoles (juce::Graphics& g, juce::Point<float> c, juce::Colour colour) // a MIDI socket
{
    g.setColour (colour);
    g.drawEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (c), 1.2f);
    for (int i = 0; i < 5; ++i)
    {
        const float a = juce::MathConstants<float>::pi * (float) i / 4.0f;
        g.fillEllipse (juce::Rectangle<float> (1.7f, 1.7f).withCentre (c.translated (2.9f * std::cos (a), 1.0f - 2.9f * std::sin (a))));
    }
}

enum class Wave { noise, square, saw, triangle };
void waveSign (juce::Graphics& g, juce::Point<float> c, Wave w)
{
    juce::Path p;
    g.setColour (silver);
    switch (w)
    {
        case Wave::noise:
            p.startNewSubPath (-3.0f, -5.5f);
            for (int i = 0; i < 5; ++i)
                p.lineTo ((i % 2 == 0 ? 6.0f : -6.0f) * (0.6f + 0.13f * (float) (i * 3 % 4)), -4.0f + 2.2f * (float) i);
            return g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation (c));
        case Wave::square:   p.addRectangle (-5.5f, -5.5f, 11.0f, 11.0f); break;
        case Wave::saw:      p.addTriangle (-5.5f, -5.5f, -5.5f, 5.5f, 5.5f, 5.5f); break;
        case Wave::triangle: p.addTriangle (0.0f, -5.5f, -6.0f, 5.5f, 6.0f, 5.5f); break;
    }
    g.fillPath (p, juce::AffineTransform::translation (c));
}

void arrow (juce::Graphics& g, juce::Point<float> c, float way)
{
    juce::Path p;
    p.addRectangle (-1.8f, -5.5f, 3.6f, 6.0f);
    p.addTriangle (-5.0f, 0.0f, 5.0f, 0.0f, 0.0f, 6.0f);
    g.setColour (silver);
    g.fillPath (p, juce::AffineTransform::scale (1.0f, way).translated (c));
}
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, white);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, juce::Colour c = silver, float size = name, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };

    // The headings, each with a red edge behind it
    const std::pair<const char*, float> headings[] { { "Kick", 190.0f }, { "Snare", 298.0f }, { "Drum 1", 520.0f }, { "Drum 2", 814.0f }, { "Hats", 1036.0f } };
    for (const auto& [text, x] : headings)
    {
        p.say (text, x + 2.0f, 104.5f, 24.0f, Face::square, red);
        p.say (text, x, 102.0f, 24.0f, Face::square, white);
    }
    for (const float x : { 222.0f, 370.0f, 667.0f, 962.0f, 1110.0f })
    {
        const float end = x > 1100 ? 610.0f : 698.0f;
        p.line ({ { x + 1.7f, 179 }, { x + 1.7f, end } }, red, 1.4f);
        p.line ({ { x, 178 }, { x, end - 1 } }, silver, 1.8f);
    }

    // The knobs' names
    static constexpr const char* names[7][4] = { { "PITCH", "DRIVE", "DECAY", "LEVEL" }, { "TONE", "NOISE", "N. DECAY", "LEVEL" }, { "FM PITCH", nullptr, "FM DEPTH", "DECAY" }, { "PITCH", "SWEEP", "SHAPE", "LEVEL" },
                                                 { "FM PITCH", nullptr, "FM DEPTH", "DECAY" }, { "PITCH", "SWEEP", "SHAPE", "LEVEL" }, { "PITCH", "FILTER", "DECAY", "LEVEL" } };
    for (int column = 0; column < 7; ++column)
        for (int row = 0; row < 4; ++row)
            if (const auto* text = names[column][row])
                say (text, columns[column], rows[row] + 72);
    const auto corner = [&] (float x, float y, float way) // the low and the high end of a tilt
    {
        juce::Path c;
        c.addTriangle (-6.0f * way, -5.0f, -6.0f * way, 5.0f, 6.0f * way, 5.0f);
        g.setColour (silver);
        g.fillPath (c, juce::AffineTransform::translation (p.map.at (x, y)));
    };
    corner (columns[1] - 46, rows[0] + 57, 1);
    corner (columns[1] + 46, rows[0] + 57, -1);
    for (const int column : { 3, 5 })
    {
        const float x = columns[column];
        arrow (g, p.map.at (x - 48, rows[1] + 54), 1.0f);
        arrow (g, p.map.at (x + 48, rows[1] + 54), -1.0f);
        juce::Path sine;
        for (int i = 0; i <= 20; ++i)
        {
            const juce::Point<float> at (-7.0f + 0.7f * (float) i, -4.5f * std::sin (juce::MathConstants<float>::twoPi * (float) i / 20.0f));
            i == 0 ? sine.startNewSubPath (at) : sine.lineTo (at);
        }
        g.setColour (silver);
        g.strokePath (sine, juce::PathStrokeType (1.8f), juce::AffineTransform::translation (p.map.at (x - 48, rows[2] + 52)));
        waveSign (g, p.map.at (x + 48, rows[2] + 52), Wave::square);
    }
    for (const float x : lampX)
        for (int i = 0; i < 4; ++i)
            waveSign (g, p.map.at (x + 32, lampY[i]), (Wave) i);

    say ("VOLUME", right, rows[0] + 72, white);
    say ("TEMPO", right, rows[1] + 72, white);
    say ("FINE", right, rows[1] + 98, red);
    say ("VALUE", right + 2, 656, white);
    say ("STEP SHIFT", right + 2, 682, red);

    // The name, leaning as if in a hurry
    {
        const juce::Graphics::ScopedSaveState saved (g);
        const auto at = p.map.at (1484, 128);
        g.addTransform (juce::AffineTransform::shear (-0.16f, -0.055f).translated (0.16f * at.y, 0.055f * at.x));
        const float size = title.length() > 6 ? 44.0f : 62.0f;
        p.say (title, 1488, 133, size, Face::wide, red);
        p.say (title, 1484, 128, size, Face::wide, white);
    }

    // The sockets: what goes in, in red
    static constexpr const char* drums[5] = { "KICK", "SNARE", "DRUM 1", "DRUM 2", "HATS" };
    for (int i = 0; i < 5; ++i)
    {
        say (drums[i], jacks[0], jackRows[i] + 51, red);
        say (drums[i], jacks[1], jackRows[i] + 51, white);
    }
    fiveHoles (g, p.map.at (jacks[2] - 14, jackRows[0] + 51), red);
    say ("IN", jacks[2] + 3, jackRows[0] + 51, red, name, 1);
    fiveHoles (g, p.map.at (jacks[2] - 21, jackRows[1] + 51), white);
    say ("OUT", jacks[2] - 4, jackRows[1] + 51, white, name, 1);
    say ("CLOCK", jacks[2], jackRows[2] + 51, red);
    say ("RESET", jacks[2], jackRows[3] + 51, red);
    static constexpr const char* outs[4] = { "OUTPUT", "PHONES", "CLOCK", "RESET" };
    for (int i = 0; i < 4; ++i)
        say (outs[i], jacks[3], jackRows[i] + 51, white);
    for (int i = 0; i < 4; ++i)
        say (juce::String (i + 1).toRawUTF8(), pageX[i], pageY + 31, white, small);
    say ("PAGE", 0.5f * (pageX[1] + pageX[2]), pageY + 58, white);

    // What the keys do after EDIT, in red under each
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    constexpr float under1 = 894, under2 = 1036;
    for (int i = 1; i <= 6; ++i)
        mutedSpeaker (g, p.map.at (x (i), under1), red);
    mutedSpeaker (g, p.map.at (x (7) - 21, under1), red);
    say ("ALL", x (7) + 13, under1, red, small);
    static constexpr const char* upper[7] = { "COPY", "CHANCE", "SAVE", "SONG", "LENGTH", "EXTEND", "DIVISION" };
    for (int i = 0; i < 7; ++i)
        say (upper[i], x (8 + i), under1, red, small);
    fiveHoles (g, p.map.at (x (15) - 14, under1), red);
    say ("CH", x (15) + 10, under1, red, small);
    const std::pair<int, const char*> lower[] { { 0, "HUMAN" }, { 1, "SWING" }, { 2, "QUANTIZE" }, { 4, "D1 WAVE" }, { 5, "D2 WAVE" }, { 6, "OH LENGTH" }, { 9, "GEN SEQ" }, { 10, "EUCLID" }, { 12, "TAP" } };
    for (const auto& [key, text] : lower)
        say (text, x (key), under2, red, small);
    static constexpr const char* clocks[3] = { "INT", "MIDI", "EXT" };
    for (int i = 0; i < 3; ++i)
    {
        say (clocks[i], x (13 + i) - 9, under2, red, small);
        clockFace (g, p.map.at (x (13 + i) + 19, under2), red);
    }

    const PanelPrinter maker (g, picture, white);
    maker.mark (886, 1086);
}

void drawKeySign (juce::Graphics& g, juce::Point<float> c, int key, bool bright)
{
    static constexpr const char* names[16] = { "EDIT", "K", "S", "D1", "D2", "CH", "OH", "STEP", "LIVE", "ROLL", "SEQ", "CLEAR", "PAGE", "", "", "" };
    const bool framed = key == 0 || key == 7 || key == 8 || key >= 13, isDrum = key >= 1 && key <= 6;
    if (framed)
    {
        g.setColour (keyInk);
        g.fillRoundedRectangle (juce::Rectangle<float> (42.0f, 40.0f).withCentre (c), 4.0f);
    }
    g.setColour (framed ? white.withMultipliedBrightness (bright ? 1.0f : 0.72f) : keyInk);
    if (key < 13)
    {
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", isDrum ? 21.0f : 12.0f, juce::Font::bold)));
        return g.drawText (names[key], juce::Rectangle<float> (54.0f, 24.0f).withCentre (c), juce::Justification::centred, false);
    }
    const auto sign = juce::Rectangle<float> (15.0f, 15.0f).withCentre (c);
    if (key == 13)
        g.fillRoundedRectangle (sign, 1.5f);
    else if (key == 14)
    {
        juce::Path play;
        play.addTriangle (sign.getX() + 1.0f, sign.getY() - 1.0f, sign.getX() + 1.0f, sign.getBottom() + 1.0f, sign.getRight() + 1.0f, c.y);
        g.fillPath (play);
    }
    else
        g.fillEllipse (sign.expanded (0.5f));
}

void drawStepNumber (juce::Graphics& g, juce::Point<float> c, int step)
{
    g.setColour (keyInk);
    g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 21.0f, juce::Font::bold)));
    g.drawText (juce::String (step + 1), juce::Rectangle<float> (54.0f, 24.0f).withCentre (c), juce::Justification::centred, false);
    if (step % 4 == 0)
        g.fillRect (juce::Rectangle<float> (18.0f, 2.0f).withCentre (c.translated (0.0f, 14.0f)));
}
} // namespace omega::bc5
