#include "UI/PanelPrinter.h"

namespace omega::ui
{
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
        case Face::name:         return make ("Segoe UI Semibold", 0.526f, 1.12f, juce::Font::plain);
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
} // namespace omega::ui
