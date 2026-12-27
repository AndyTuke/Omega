#include "UI/Rd9Print.h"

namespace omega::rd9::print
{
namespace
{
using omega::ui::Face;
constexpr float capitals = 13.5f, thin = 1.0f;

struct Printer : omega::ui::PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}

    // As wide as on the original, whatever our letters are.
    void fitted (const juce::String& text, float l, float r, float py, float high, Face face, juce::Colour colour) const
    {
        const auto box = lineOf (text, high, face).getBoundingBox (0, -1, true);
        const juce::Graphics::ScopedSaveState asItWas (g);
        g.addTransform (juce::AffineTransform::scale ((map.x (r) - map.x (l)) / box.getWidth(), 1.0f, map.x (l), 0.0f));
        say (text, l, py, high, face, colour, 1);
    }
    void label (const juce::String& text, float px, float py) const { say (text, px, py, capitals, Face::narrowBold); }
    void onBlock (const juce::String& text, float px, float py) const { say (text, px, py, capitals, Face::narrowBold, cream); }
    // Marks round a knob, in the panel's own pixels, as knobs keep their shape.
    void marks (float px, float py, int count) const
    {
        const auto c = map.at (px, py);
        g.setColour (ink);
        for (int i = 0; i < count; ++i)
        {
            const float a = juce::degreesToRadians (-150.0f + 300.0f * (float) i / (float) (count - 1));
            const juce::Point<float> way { std::sin (a), -std::cos (a) };
            g.drawLine ({ c + way * 19.5f, c + way * 24.0f }, thin);
        }
    }
    void tab (const juce::String& text, float px, float py, float w) const // a heading on a frame's edge
    {
        solid (px - w * 0.5f, py - 10.0f, px + w * 0.5f, py + 10.0f, 2.5f, block);
        onBlock (text, px, py);
    }
    void box (float l, float t, float r, float b) const { frame (l, t, r, b, 4.0f, ink, thin); }
    void rule (float px, float from, float to) const { line ({ { px, from }, { px, to } }, ink, thin); }
};

void paintLeft (const Printer& p)
{
    p.mark (260, 140);
    p.label ("MASTER", 125, 110);
    p.label ("PHONES", 382, 110);
    for (const float x : { 125.0f, 382.0f })
        for (const float y : { 155.0f, 275.0f, 408.0f })
            p.marks (x, y, 21);

    p.box (85, 212, 433, 454);
    p.tab ("FX", 260, 212, 58);
    p.label ("CUTOFF", 125, 230);
    p.fitted ("RESONANCE", 344, 422, 230, capitals, Face::narrowBold, ink);
    p.label ("ANALOG FILTER", 260, 319);
    p.line ({ { 125, 313 }, { 125, 321 }, { 192, 321 } }, p.ink, thin);
    p.line ({ { 382, 313 }, { 382, 321 }, { 328, 321 } }, p.ink, thin);
    p.label ("WAVE DESIGNER", 260, 353);
    p.line ({ { 125, 353 }, { 125, 346 }, { 190, 346 } }, p.ink, thin);
    p.line ({ { 382, 353 }, { 382, 346 }, { 330, 346 } }, p.ink, thin);
    const auto tip = p.map.at (260, 329);
    juce::Path arrow;
    arrow.addTriangle (tip.x, tip.y, tip.x - 5.0f, tip.y + 5.0f, tip.x + 5.0f, tip.y + 5.0f);
    arrow.addRectangle (juce::Rectangle<float> (4.0f, 3.5f).withCentre (tip.translated (0.0f, 6.0f)));
    p.g.setColour (p.ink);
    p.g.fillPath (arrow);
    p.label ("ATTACK", 125, 364);
    p.label ("SUSTAIN", 382, 364);
    p.label ("SIG", 216, 395);

    p.box (85, 477, 433, 546);
    p.tab ("EDIT", 260, 477, 58);
    p.box (85, 569, 433, 640);
    p.tab ("MODE", 260, 569, 58);
    p.box (85, 662, 433, 721);
    p.tab ("SYNC", 260, 662, 58);
    const char* sync[] = { "INT", "MIDI", "USB", "TRIG" };
    for (int i = 0; i < 4; ++i)
        p.label (sync[i], 213.0f + 58.3f * (float) i, 705);
}

void paintStrips (const Printer& p)
{
    struct Strip { const char* name; float from, to; };
    static constexpr Strip headings[] = { { "", 453, 578 }, { "BASS DRUM", 583, 745 }, { "SNARE DRUM", 749, 911 }, { "LOW TOM", 916, 1078 }, { "MID TOM", 1083, 1245 },
                                        { "HI TOM", 1250, 1412 }, { "", 1416, 1579 }, { "HI HAT", 1583, 1746 }, { "CYMBAL", 1750, 1910 } }; // ACCENT's name is a key
    p.rule (447, 211, 714);
    p.rule (1917, 211, 714);
    for (const auto& s : headings)
    {
        p.solid (s.from, 211, s.to, 238, 0.0f, block);
        p.say (s.name, (s.from + s.to) * 0.5f, headingRow, 15, Face::wide, orange);
        if (s.to < 1900.0f)
            p.rule (s.to + 2.5f, 245, 714);
    }
    p.fitted ("RIM SHOT", 1422, 1504, headingRow, 15, Face::wide, orange);
    p.fitted ("CLAP", 1515, 1562, headingRow, 15, Face::wide, orange);
    for (const auto& k : knobs)
    {
        const juce::String name (k.name);
        if (name.length() > 8) // CRASH TUNE and its neighbours have little room
            p.fitted (name, k.x - 37.0f, k.x + 37.0f, k.y - 46.0f, 12.0f, Face::wide, ink);
        else
            p.say (name, k.x, k.y - 46.0f, 12.0f, Face::wide);
        p.marks (k.x, k.y, 11);
    }
}

void paintKeys (const Printer& p)
{
    p.onBlock ("DATA", 473, 843);
    const auto wheel = p.map.at (473, 794);
    p.dot (wheel, 23.0f, cream);
    for (int i = 0; i < 24; ++i)
        p.dot (wheel.getPointOnCircumference (20.6f, juce::MathConstants<float>::twoPi * (float) i / 24.0f), 1.0f, block);
    const char* data[] = { "TEMPO", "SWING", "PROB", "FLAM" };
    for (int i = 0; i < 4; ++i)
        p.onBlock (data[i], 559.0f + 58.3f * (float) i, 776);
    for (int i = 0; i < 4; ++i)
        p.onBlock (juce::String (16 * (i + 1)), 944.0f + 62.7f * (float) i, 776);
    for (int i = 0; i < 4; ++i)
        p.onBlock (juce::String (1 << i), 1236.0f + 77.0f * (float) i, 776);
    for (const auto& [text, x] : { std::pair ("STEP", 1544.0f), std::pair ("NOTE", 1621.0f) })
    {
        p.say (text, x, 757, 12.5f, Face::narrowBold, cream);
        p.say ("REPEAT", x, 777, 12.5f, Face::narrowBold, cream);
    }

    p.box (1791, 733, 1916, 852);
    p.tab ("TRACK", 1853, 733, 60);
    p.rule (1853, 794, 806);
    p.line ({ { 1856, 879 }, { 1856, 866 }, { 1810, 866 } }, cream, 1.8f);
    const auto to = p.map.at (1797, 866);
    juce::Path back;
    back.addTriangle (to.x, to.y, to.x + 9.0f, to.y - 4.5f, to.x + 9.0f, to.y + 4.5f);
    p.g.setColour (cream);
    p.g.fillPath (back);

    const char* functions[] = { "MIDI", "USB", "CLOCK", "MAP", "PREFS", "FILTER", "POLY", "RAND", "PROB", "FLAM", "RPT", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    for (int i = 0; i < 16; ++i)
    {
        p.label (functions[i], stepX (i), 870);
        p.say (juce::String (i < 12 ? i + 1 : i - 11), stepX (i), 1005, 21, Face::narrowBold, cream);
    }

    // Which keys are the bank's rhythms, and which its fills.
    const auto sign = [&p] (const juce::String& text, float l, float r, float way)
    {
        p.solid (l, 994, r, 1016, 2.5f, cream);
        p.label (text, (l + r) * 0.5f, 1005);
        const auto from = p.map.at (way > 0.0f ? r : l, 1005);
        juce::Path arrow;
        arrow.addTriangle (from.x + way * 14.0f, from.y, from.x + way * 7.0f, from.y - 4.5f, from.x + way * 7.0f, from.y + 4.5f);
        arrow.addRectangle (juce::Rectangle<float> (8.0f, 2.0f).withCentre (from.translated (way * 4.0f, 0.0f)));
        p.g.setColour (cream);
        p.g.fillPath (arrow);
    };
    sign ("BASIC RHYTHM", 251, 374, 1.0f);
    sign ("INTRO/FILL IN", 1801, 1908, -1.0f);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line)
{
    const Printer p (g);
    p.fitted (title, 448, 795, 149, 76, Face::square, ink);
    p.fitted (line, 1337, 1915, 173, 31, Face::square, ink);
    paintLeft (p);
    paintStrips (p);
    paintKeys (p);
}
} // namespace omega::rd9::print
