#include "UI/Rd8Print.h"
#include "Audio/Rd8Params.h"

#include <array>

namespace omega::rd8::print
{
namespace
{
using omega::ui::Face;
constexpr float capitals = 13.0f, thin = 1.0f;

struct Printer : omega::ui::PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}

    static juce::Point<float> outwards (float degrees)
    {
        const float a = juce::degreesToRadians (degrees);
        return { std::sin (a), -std::cos (a) };
    }
    void label (const juce::String& text, float px, float py) const { say (text, px, py, capitals, Face::narrowBold); }
    void onGrey (const juce::String& text, float px, float py) const { say (text, px, py, capitals, Face::narrowBold, dark); }
    // Eleven marks round a knob, in the panel's own pixels, as knobs keep their shape.
    void marks (float px, float py, int count = 11) const
    {
        const auto c = map.at (px, py);
        g.setColour (ink);
        for (int i = 0; i < count; ++i)
        {
            const auto way = outwards (-150.0f + 300.0f * (float) i / (float) (count - 1));
            g.drawLine ({ c + way * 20.0f, c + way * 24.5f }, thin);
        }
    }
    void original (float px, float py, float turned) const // the dot where a knob the original has not got is like it
    {
        dot (map.at (px, py) + outwards (-150.0f + 300.0f * turned) * 23.0f, 1.7f, orange);
    }
    void tab (const juce::String& text, float px, float py, float w) const // a heading on the frame's edge
    {
        solid (px - w * 0.5f, py - 9.5f, px + w * 0.5f, py + 9.5f, 2.5f, juce::Colour (0xff6d7289));
        onGrey (text, px, py);
    }
    // A drum's name on its cream card: capitals big, the rest small capitals.
    void name (const juce::String& text, float px, float py) const
    {
        solid (px - 45.0f, py - 18.0f, px + 45.0f, py + 18.0f, 3.0f, cream);
        const auto widthOf = [&] (const juce::String& s, float high) { return lineOf (s, high, Face::narrowBold).getBoundingBox (0, -1, true).getWidth() / map.scaleX; };
        constexpr float room = 82.0f;
        const float big = 16.5f, small = 12.8f;
        struct Run { juce::String text; float high; };
        std::vector<Run> runs;
        for (const auto c : text)
        {
            const float high = juce::CharacterFunctions::isUpperCase (c) ? big : small;
            if (runs.empty() || (runs.back().high != high && c != ' '))
                runs.push_back ({ {}, high });
            runs.back().text += juce::String::charToString (juce::CharacterFunctions::toUpperCase (c));
        }
        float whole = 0.0f;
        for (const auto& r : runs)
            whole += widthOf (r.text, r.high);
        const float fit = std::min (1.0f, room / whole);
        whole *= fit;
        for (auto& r : runs)
            r.high *= fit;
        float x = px - whole * 0.5f;
        for (const auto& r : runs)
        {
            say (r.text, x, py + (big * fit - r.high) * 0.5f, r.high, Face::narrowBold, dark, 1);
            x += widthOf (r.text, r.high);
        }
    }
};

void paintTitle (const Printer& p, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const auto widthOf = [&] (const juce::String& s, float high, Face f) { return p.lineOf (s, high, f).getBoundingBox (0, -1, true).getWidth() / picture.scaleX; };
    p.say (title, 1888, 169, 27, Face::narrow, orange, -1);
    p.say (line, 1888.0f - widthOf (title, 27, Face::narrow) - 36.0f, 165, 36, Face::narrow, orange, -1);
    p.say (side, 470, 172, 21, Face::narrowThin, ink, 1);
    p.solid (475, 203, 1882, 208, 0.0f);
}

void paintLeft (const Printer& p)
{
    p.mark (282, 150);
    p.label ("MASTER", 159, 117);
    p.label ("PHONES", 405, 117);
    for (const float x : { 159.0f, 405.0f })
        for (const float y : { 167.0f, 280.0f, 408.0f })
            p.marks (x, y, 21);

    p.frame (113, 213, 451, 448);
    p.tab ("FX", 282, 213, 56);
    p.label ("CUTOFF", 159, 231);
    p.say ("RESONANCE", 399, 231, 11.8f, Face::narrowBold);
    p.say ("ANALOG FILTER", 282, 315, capitals, Face::narrowBold);
    p.line ({ { 159, 314 }, { 163, 319 }, { 218, 319 } }, p.ink, thin);
    p.line ({ { 405, 314 }, { 401, 319 }, { 346, 319 } }, p.ink, thin);
    p.say ("WAVE DESIGNER", 282, 348, capitals, Face::narrowBold);
    p.line ({ { 159, 350 }, { 163, 344 }, { 217, 344 } }, p.ink, thin);
    p.line ({ { 405, 350 }, { 401, 344 }, { 347, 344 } }, p.ink, thin);
    const auto tip = p.map.at (282, 325);
    juce::Path arrow;
    arrow.addTriangle (tip.x, tip.y, tip.x - 5.0f, tip.y + 5.0f, tip.x + 5.0f, tip.y + 5.0f);
    p.g.setColour (p.ink);
    p.g.fillPath (arrow);
    p.g.fillRect (juce::Rectangle<float> (4.0f, 3.5f).withCentre (tip.translated (0.0f, 6.5f)));
    p.label ("ATTACK", 159, 359);
    p.label ("SUSTAIN", 405, 359);
    p.label ("SIG", 242, 392);

    p.frame (113, 469, 451, 538);
    p.tab ("EDIT", 282, 469, 56);
    p.frame (113, 559, 451, 628);
    p.tab ("MODE", 282, 559, 56);
    p.frame (113, 649, 451, 707);
    p.tab ("SYNC", 282, 649, 56);
    const char* sync[] = { "INT", "MIDI", "USB", "TRIG" };
    for (int i = 0; i < 4; ++i)
        p.label (sync[i], 239.0f + 56.7f * (float) i, 691);
}

void paintStrips (const Printer& p)
{
    struct Strip { const char *middle, *low, *name, *other; };
    static constexpr Strip printed[numVoices] = {
        { "TUNING", "", "ACcent", "" }, { "TONE", "DECAY", "Bass Drum", "" }, { "TONE", "SNAPPY", "Snare Drum", "" },
        { "TUNING", "", "Low Tom", "Low Conga" }, { "TUNING", "", "Mid Tom", "Mid Conga" }, { "TUNING", "", "Hi Tom", "Hi Conga" },
        { "", "", "Rim Shot", "CLaves" }, { "OFFSET", "", "hand ClaP", "MAracas" }, { "", "", "Cow Bell", "" },
        { "TONE", "DECAY", "CYmbal", "" }, { "TONE", "DECAY", "Open Hat", "" }, { "TONE", "", "Closed Hat", "" } };
    for (int i = 0; i < numVoices; ++i)
    {
        const float x = stripX (i);
        const auto& s = printed[i];
        // The lines between the strips; ACCENT's lower knob is the bass drum's, so that one is broken by its row.
        if (i == 0)
            p.line ({ { x - 59, 205 }, { x - 59, 707 } }, p.ink, thin);
        if (i == 0)
        {
            p.line ({ { x + 59, 213 }, { x + 59, 332 } }, p.ink, thin);
            p.line ({ { x + 59, 485 }, { x + 59, 707 } }, p.ink, thin);
            p.line ({ { x + 41, middleRow }, { x + 77, middleRow } }, p.ink, thin);
        }
        else
            p.line ({ { x + 59, i == numVoices - 1 ? 205.0f : 213.0f }, { x + 59, 707 } }, p.ink, thin);

        p.label ("LEVEL", x, 231);
        p.marks (x, levelRow);
        p.original (x, levelRow, 0.77f);
        for (const auto& [text, y] : { std::pair (s.middle, middleRow), std::pair (s.low, lowRow) })
            if (*text != 0)
            {
                p.label (text, x, y - 49.0f);
                p.marks (x, y);
            }
        p.name (s.name, x, nameRow);
        if (*s.other != 0)
            p.name (s.other, x, 529);
    }
    p.original (stripX (accent), middleRow, asTheOriginal);
    for (const int v : { (int) handClap, (int) openHat, (int) closedHat })
        p.original (stripX (v), middleRow, middleDot);
}

void paintKeys (const Printer& p)
{
    p.say ("DATA", 491, 820, 11.5f, Face::narrowBold, dark);
    const char* data[] = { "TEMPO", "SWING", "PROB", "FLAM" };
    for (int i = 0; i < 4; ++i)
        p.say (data[i], 574.0f + 56.3f * (float) i, 761, 12.0f, Face::narrowBold, dark);
    for (int i = 0; i < 4; ++i)
        p.onGrey (juce::String (16 * (i + 1)), 946.0f + 60.7f * (float) i, 761);
    for (int i = 0; i < 4; ++i)
        p.onGrey (juce::String (1 << i), 1228.0f + 74.3f * (float) i, 761);
    p.onGrey ("STEP", 1525, 745);
    p.onGrey ("REPEAT", 1525, 761);
    p.onGrey ("NOTE", 1600, 745);
    p.onGrey ("REPEAT", 1600, 761);

    p.frame (1765, 718, 1886, 834);
    p.tab ("TRACK", 1825, 718, 58);
    p.line ({ { 1825, 773 }, { 1825, 787 } }, p.ink, thin);
    p.line ({ { 1827, 860 }, { 1827, 847 }, { 1782, 847 } }, dark, 1.6f);
    const auto to = p.map.at (1770, 847);
    juce::Path back;
    back.addTriangle (to.x, to.y, to.x + 8.0f, to.y - 4.0f, to.x + 8.0f, to.y + 4.0f);
    p.g.setColour (dark);
    p.g.fillPath (back);

    const char* functions[] = { "MIDI", "USB", "CLOCK", "MAP", "PREFS", "FILTER", "POLY", "RAND", "PROB", "FLAM", "RPT", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    for (int i = 0; i < 16; ++i)
    {
        p.say (functions[i], stepX (i), 846, capitals, Face::narrowBold, cream);
        p.say (juce::String (i < 12 ? i + 1 : i - 11), stepX (i), 981, 19, Face::narrowBold, dark);
    }

    // Which keys are the bank's rhythms, and which its fills.
    const auto sign = [&p] (const juce::String& text, float l, float r, float way)
    {
        p.solid (l, 970, r, 991, 2.5f, dark);
        p.say (text, (l + r) * 0.5f, 981, capitals, Face::narrowBold, juce::Colour (0xff9ba0b6));
        const auto from = p.map.at (way > 0.0f ? r : l, 981);
        juce::Path arrow;
        arrow.addTriangle (from.x + way * 14.0f, from.y, from.x + way * 7.0f, from.y - 4.0f, from.x + way * 7.0f, from.y + 4.0f);
        arrow.addRectangle (juce::Rectangle<float> (8.0f, 2.0f).withCentre (from.translated (way * 4.0f, 0.0f)));
        p.g.setColour (dark);
        p.g.fillPath (arrow);
    };
    sign ("BASIC RHYTHM", 271, 401, 1.0f);
    sign ("INTRO/FILL IN", 1766, 1882, -1.0f);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const Printer p (g);
    paintTitle (p, title, line, side);
    paintLeft (p);
    paintStrips (p);
    paintKeys (p);
}
} // namespace omega::rd8::print
