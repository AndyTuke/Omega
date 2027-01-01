#include "UI/PanelPrinter.h"

namespace omega::ui
{
namespace
{
// The middles of a letter's strokes: places as two digits, across and down in tenths (a: ten), strokes parted by |.
struct SquareLetter { char letter; float width; const char* strokes; };
constexpr SquareLetter squareLetters[] = {
    { 'A', 1.0f, "0a 00 a0 aa|06 a6" }, { 'B', 1.0f, "00 a0 aa 0a 00|05 a5" }, { 'C', 1.0f, "a0 00 0a aa" }, { 'D', 1.0f, "00 a0 aa 0a 05" },
    { 'E', 1.0f, "a0 00 0a aa|05 95" }, { 'F', 1.0f, "a0 00 0a|05 95" }, { 'G', 1.0f, "a0 00 0a aa a5 65" }, { 'H', 1.0f, "00 0a|a0 aa|05 a5" },
    { 'I', 0.0f, "00 0a" }, { 'J', 1.0f, "a0 aa 0a 07" }, { 'K', 1.0f, "00 0a|05 45 a0|45 aa" }, { 'L', 0.9f, "00 0a aa" },
    { 'M', 1.3f, "0a 00 a0 aa|50 5a" }, { 'N', 1.0f, "0a 00 a0 aa" }, { 'O', 1.0f, "50 a0 aa 0a 00 50" }, { 'P', 1.0f, "00 a0 a5 05 0a" },
    { 'Q', 1.0f, "50 a0 aa 0a 00 50|67 aa" }, { 'R', 1.0f, "00 a0 a5 05 0a|85 a7 aa" }, { 'S', 1.0f, "a0 00 05 a5 aa 0a" }, { 'T', 1.0f, "00 a0|50 5a" },
    { 'U', 1.0f, "00 0a aa a0" }, { 'V', 1.0f, "00 5a a0" }, { 'W', 1.3f, "00 0a aa a0|50 5a" }, { 'X', 1.0f, "00 aa|a0 0a" },
    { 'Y', 1.0f, "00 05 a5 a0|55 5a" }, { 'Z', 1.0f, "00 a0 0a aa" }, { '-', 0.55f, "05 a5" },
    { '0', 1.0f, "50 a0 aa 0a 00 50" }, { '1', 0.4f, "00 a0 aa" }, { '2', 1.0f, "00 a0 a5 05 0a aa" }, { '3', 1.0f, "00 a0 aa 0a|25 a5" },
    { '4', 1.0f, "00 05 a5|a0 aa" }, { '5', 1.0f, "a0 00 05 a5 aa 0a" }, { '6', 1.0f, "a0 00 0a aa a4 04" }, { '7', 1.0f, "00 a0 aa" },
    { '8', 1.0f, "00 a0 aa 0a 00|05 a5" }, { '9', 1.0f, "a6 06 00 a0 aa 0a" } };
} // namespace

void PanelPrinter::squared (const juce::String& text, float l, float t, float r, float b, juce::Colour colour) const
{
    // Drawn with strokes 0.24 of the letters' height, whose middles are 0.76 apart, then stretched to fill the box.
    constexpr float thick = 0.24f, high = 1.0f - thick, wide = 0.82f, space = 0.36f;
    const auto tenths = [] (char c) { return c == 'a' ? 1.0f : (float) (c - '0') * 0.1f; };
    juce::Path all;
    float x = thick * 0.5f;
    for (const auto c : text.toUpperCase())
    {
        const auto* letter = std::find_if (std::begin (squareLetters), std::end (squareLetters), [c] (const auto& q) { return (juce::juce_wchar) q.letter == c; });
        if (letter == std::end (squareLetters))
        {
            x += 0.45f;
            continue;
        }
        juce::Path strokes;
        bool start = true;
        for (const char* p = letter->strokes; *p != 0;)
        {
            if (*p == '|' || *p == ' ')
            {
                start = *p++ == '|';
                continue;
            }
            const juce::Point<float> at { x + tenths (p[0]) * wide * letter->width, thick * 0.5f + tenths (p[1]) * high };
            start ? strokes.startNewSubPath (at) : strokes.lineTo (at);
            start = false;
            p += 2;
        }
        juce::Path outline;
        juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::square).createStrokedPath (outline, strokes.createPathWithRoundedCorners (0.17f), {}, 60.0f);
        all.addPath (outline);
        x += wide * letter->width + space;
    }
    const auto box = map.box (l, t, r, b);
    g.setColour (colour);
    g.fillPath (all, all.getTransformToScaleToFit (box, false));
}

juce::Font PanelPrinter::fontOf (Face face, float capitals) const
{
    const float cap = capitals * map.scaleY;
    const auto make = [cap] (const char* family, float capShare, float stretch, int style)
    {
        return juce::Font (juce::FontOptions (family, cap / capShare, style).withHorizontalScale (stretch));
    };
    switch (face)
    {
        case Face::wide:         return make ("Arial", 0.640f, 1.02f, juce::Font::bold);
        case Face::wideThin:     return make ("Arial", 0.640f, 1.04f, juce::Font::plain);
        case Face::square:       return make ("Bahnschrift", 0.65f, 1.24f, juce::Font::bold);
        case Face::narrow:       return make ("Bahnschrift", 0.65f, 1.07f, juce::Font::plain);
        case Face::narrowThin:   return make ("Bahnschrift Light", 0.585f, 0.98f, juce::Font::plain);
        case Face::narrowBold:   return make ("Bahnschrift", 0.65f, 0.96f, juce::Font::bold);
        case Face::medium:       return make ("Bahnschrift SemiBold", 0.64f, 0.97f, juce::Font::plain);
        case Face::heavy:        return make ("Bahnschrift SemiBold", 0.64f, 0.98f, juce::Font::plain);
        case Face::name:         return make ("Segoe UI Semibold", 0.526f, 1.12f, juce::Font::plain);
        case Face::humanist:     return make ("Candara", 0.505f, 1.04f, juce::Font::plain);
        case Face::serifUpright: return make ("Times New Roman", 0.575f, 1.0f, juce::Font::plain);
        case Face::serifBold:    return make ("Times New Roman", 0.575f, 1.0f, juce::Font::bold);
        case Face::serif:        break;
    }
    return make ("Times New Roman", 0.575f, 1.0f, juce::Font::italic);
}

juce::GlyphArrangement PanelPrinter::lineOf (const juce::String& text, float capitals, Face face) const
{
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (fontOf (face, capitals), text, 0.0f, 0.0f);
    return glyphs;
}

void PanelPrinter::say (const juce::String& text, float px, float py, float capitals, Face face, juce::Colour colour, int align) const
{
    auto glyphs = lineOf (text, capitals, face);
    const float width = glyphs.getBoundingBox (0, -1, true).getWidth();
    const auto c = map.at (px, py);
    const float left = align < 0 ? c.x - width : align > 0 ? c.x : c.x - width * 0.5f;
    glyphs.moveRangeOfGlyphs (0, -1, left, c.y + capitals * map.scaleY * 0.5f);
    g.setColour (colour);
    glyphs.draw (g);
    if (face == Face::heavy) // heavier than the typeface goes: its outline thickened
        thicken (g, glyphs, capitals * map.scaleY);
}

void PanelPrinter::thicken (juce::Graphics& g, const juce::GlyphArrangement& glyphs, float capitals)
{
    juce::Path letters;
    glyphs.createPath (letters);
    g.strokePath (letters, juce::PathStrokeType (capitals * 0.075f, juce::PathStrokeType::curved));
}

void PanelPrinter::heavy (juce::Graphics& g, const juce::String& text, juce::Point<float> centre, float capitals)
{
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (juce::Font (juce::FontOptions ("Bahnschrift SemiBold", capitals / 0.64f, juce::Font::plain)), text, 0.0f, 0.0f);
    glyphs.moveRangeOfGlyphs (0, -1, centre.x - glyphs.getBoundingBox (0, -1, true).getWidth() * 0.5f, centre.y + capitals * 0.5f);
    glyphs.draw (g);
    thicken (g, glyphs, capitals);
}

void PanelPrinter::mark (float px, float py) const
{
    g.setColour (ink);
    g.setFont (markFont());
    g.drawText ("omega", juce::Rectangle<float> (220.0f, 60.0f).withCentre (map.at (px, py)), juce::Justification::centred, false);
}

void PanelPrinter::frame (float l, float t, float r, float b, float corner, juce::Colour colour, float thick) const
{
    g.setColour (colour);
    g.drawRoundedRectangle (map.box (l, t, r, b), corner, thick);
}

void PanelPrinter::solid (float l, float t, float r, float b, float corner, juce::Colour colour) const
{
    g.setColour (colour);
    g.fillRoundedRectangle (map.box (l, t, r, b), corner);
}

void PanelPrinter::line (std::initializer_list<juce::Point<float>> points, juce::Colour colour, float thick) const
{
    juce::Path p;
    p.startNewSubPath (map.at (points.begin()->x, points.begin()->y));
    for (const auto& q : points)
        p.lineTo (map.at (q.x, q.y));
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::mitered));
}

void PanelPrinter::dot (juce::Point<float> middle, float radius, juce::Colour colour) const
{
    g.setColour (colour);
    g.fillEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (middle));
}

void PanelPrinter::heading (const juce::String& text, float px, float py, float l, float r, float capitals, Face face, float thick, float drop) const
{
    say (text, px, py, capitals, face, ink);
    const float gap = lineOf (text, capitals, face).getBoundingBox (0, -1, true).getWidth() * 0.5f + 5.0f;
    const auto middle = map.at (px, py);
    for (const float side : { -1.0f, 1.0f })
    {
        const float end = map.x (side < 0.0f ? l : r), down = drop * map.scaleY, corner = std::min (3.0f, std::fabs (down));
        juce::Path p;
        p.startNewSubPath (middle.x + side * gap, middle.y);
        if (down == 0.0f)
            p.lineTo (end, middle.y);
        else
        {
            p.lineTo (end - side * corner, middle.y);
            p.quadraticTo (end, middle.y, end, middle.y + std::copysign (corner, down));
            p.lineTo (end, middle.y + down);
        }
        g.setColour (ink);
        g.strokePath (p, juce::PathStrokeType (thick));
    }
}
void PanelPrinter::slot (juce::Graphics& g, juce::Point<float> c, float along, float wide, bool across)
{
    const auto area = juce::Rectangle<float> (across ? along : wide, across ? wide : along).withCentre (c);
    const float round = std::min (2.2f, wide * 0.35f);
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.fillRoundedRectangle (area.expanded (0.8f).translated (0.0f, 0.8f), round);
    g.setGradientFill ({ juce::Colour (0xff020202), area.getX(), area.getY(), juce::Colour (0xff121212), area.getX(), area.getBottom(), false });
    g.fillRoundedRectangle (area, round);
}

void PanelPrinter::marks (juce::Point<float> c, float from, float to, int count, float inner, float outer, float thick) const
{
    g.setColour (ink);
    for (int i = 0; i < count; ++i)
    {
        const float a = juce::degreesToRadians (from + (to - from) * (float) i / (float) std::max (1, count - 1));
        const juce::Point<float> way { std::sin (a), -std::cos (a) };
        g.drawLine ({ c + way * inner, c + way * outer }, thick);
    }
}

} // namespace omega::ui
