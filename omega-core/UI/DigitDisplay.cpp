#include "UI/DigitDisplay.h"

namespace omega::ui
{
namespace
{
// Bits: top, top right, bottom right, bottom, bottom left, top left, middle.
int segmentsOf (juce::juce_wchar c)
{
    constexpr int numbers[] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
    if (c >= '0' && c <= '9')
        return numbers[c - '0'];
    switch (c)
    {
        case 'A': return 0x77;
        case 'b': return 0x7c;
        case 'C': return 0x39;
        case 'c': return 0x58;
        case 'd': return 0x5e;
        case 'E': return 0x79;
        case 'F': return 0x71;
        case 'G': return 0x3d;
        case 'H': return 0x76;
        case 'I': return 0x06;
        case 'i': return 0x04;
        case 'h': return 0x74;
        case 'K': return 0x75;
        case 'M': return 0x37;
        case 'm': return 0x37;
        case 'V': return 0x3e;
        case 'W': return 0x7e;
        case 'X': return 0x76;
        case 'Z': return 0x5b;
        case 'l': return 0x38;
        case '_': return 0x08;
        case '\'': return 0x02;
        case '^': return 0x01;
        case 'J': return 0x1e;
        case 'L': return 0x38;
        case 'n': return 0x54;
        case 'o': return 0x5c;
        case 'P': return 0x73;
        case 'q': return 0x67;
        case 'r': return 0x50;
        case 'S': return 0x6d;
        case 't': return 0x78;
        case 'T': return 0x31;
        case 'U': return 0x3e;
        case 'u': return 0x1c;
        case 'y': return 0x6e;
        case '-': return 0x40;
        case ']': return 0x03; // hooks at the top and at the bottom: up and down
        case '[': return 0x0c;
        default:  return 0;
    }
}

void paintDigit (juce::Graphics& g, juce::Point<float> c, int lit, bool point, juce::Colour red, juce::Colour ghost, bool glows = true)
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
        if (on && glows)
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
} // namespace

void DigitDisplay::paint (juce::Graphics& g)
{
    if (liquid)
        return paintLiquid (g);
    const float shrink = (float) getWidth() / (float) widthOf (count);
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
    const bool isRed = unlit == colour::digitUnlit;
    g.setGradientFill ({ isRed ? juce::Colour (0xff170f10) : juce::Colour (0xff07080c), window.getX(), window.getY(), isRed ? juce::Colour (0xff261b1c) : juce::Colour (0xff0e1015), window.getRight(), window.getBottom(), false });
    g.fillRect (window);

    // Right-aligned, a point belonging to the digit before it.
    std::array<juce::juce_wchar, 12> shown {};
    std::array<bool, 12> point {};
    const auto characters = [&] { int n = 0; for (int i = 0; i < text.length(); ++i) n += text[i] == '.' ? 0 : 1; return n; };
    int place = onLeft ? std::min (count, characters()) - 1 : count - 1;
    for (int i = text.length(); --i >= 0 && place >= 0;)
        if (text[i] == '.')
            point[(size_t) place] = true;
        else
            shown[(size_t) place--] = text[i];
    constexpr float pitch = 28.0f;
    for (int i = 0; i < count; ++i)
        paintDigit (g, r.getCentre().translated (((float) i - 0.5f * (float) (count - 1)) * pitch - 1.0f, 0.0f), segmentsOf (shown[(size_t) i]), point[(size_t) i], lit, unlit);
    // The room in the glass: a faint slanting sheen.
    juce::Path sheen;
    sheen.addQuadrilateral (window.getX(), window.getY(), window.getX() + window.getWidth() * 0.62f, window.getY(),
                            window.getX() + window.getWidth() * 0.44f, window.getBottom(), window.getX(), window.getBottom());
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.075f), window.getX(), window.getY(), juce::Colours::white.withAlpha (0.015f), window.getX(), window.getBottom(), false });
    g.fillPath (sheen);
}

// A liquid crystal display: dark bars, leaning a little, on a grey green glass that the room lights.
void DigitDisplay::paintLiquid (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setGradientFill ({ unlit.darker (0.28f), r.getX(), r.getY(), unlit.brighter (0.06f), r.getX(), r.getBottom(), false });
    g.fillRect (r);
    g.setColour (juce::Colours::black.withAlpha (0.35f)); // the shadow of the case
    g.fillRect (r.withHeight (2.0f));
    g.fillRect (r.withWidth (1.5f));
    {
        const juce::Graphics::ScopedSaveState keep (g);
        const float size = r.getHeight() / 46.0f, pitch = 26.0f;
        g.addTransform (juce::AffineTransform::scale (size).translated (r.getCentreX(), r.getCentreY()));
        int place = count;
        bool point = false;
        for (int i = text.length(); --i >= 0 && place > 0;)
        {
            if (text[i] == '.')
            {
                point = true;
                continue;
            }
            const float x = ((float) --place - 0.5f * (float) (count - 1)) * pitch - 1.0f;
            paintDigit (g, { x, 0.0f }, segmentsOf (text[i]), point, lit, juce::Colours::transparentBlack, false);
            point = false;
        }
    }
    if (drawOver)
        drawOver (g, r);
}

void DigitDisplay::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (wheelScroll::passesOn (e))
        return juce::Component::mouseWheelMove (e, w);
    if (w.deltaY != 0.0f)
        onTurn (w.deltaY > 0.0f ? 1 : -1);
    status.show (hint());
}
} // namespace omega::ui
