#include "UI/BmxPrint.h"

namespace omega::bmx::print
{
namespace
{
using omega::ui::Face;
constexpr float capitals = 12.0f, thick = 1.4f;

struct Printer : omega::ui::PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, white) {}

    void label (const char* text, float px, float py) const { say (text, px, py, capitals, Face::square); }
    void title (const char* text, float px, float py, float l, float r) const { heading (text, px, py, l, r, capitals, Face::square, thick); }
};

// Forty-eight blue lines across the panel, parted where its sections meet. The faders' slots go through them.
void paintLines (const Printer& p)
{
    constexpr float top = 163.8f, pitch = 18.55f, bottomOfSections = 377.0f;
    juce::Graphics::ScopedSaveState saved (p.g);
    for (int card = 0; card < 8; ++card)
        p.g.excludeClipRegion (juce::Rectangle<int> (10, 105).withCentre (spot (columnX (card), faderRow)));
    p.g.setColour (blue);
    const auto line = [&p] (float l, float r, float y) { p.g.fillRect (juce::Rectangle<float>::leftTopRightBottom (picture.x (l), picture.y (y) - 0.6f, picture.x (r), picture.y (y) + 0.6f)); };
    for (int i = 0; i < 48; ++i)
    {
        const float y = top + pitch * (float) i;
        line (54, 1019, y);
        if (y < bottomOfSections)
        {
            line (1037, 1185, y);
            line (1196, 1639, y);
            line (1649, 1946, y);
        }
        else
            line (1037, 1946, y);
    }
}

void paintName (const Printer& p, const juce::String& title, const juce::String& subtitle)
{
    constexpr float left = 150.0f, right = 340.0f, middle = 117.0f, high = 63.0f;
    const auto glyphs = p.lineOf (title, high, Face::serifBold);
    const auto box = glyphs.getBoundingBox (0, -1, true);
    const float squeeze = juce::jlimit (0.4f, 1.3f, (picture.x (right) - picture.x (left)) / box.getWidth());
    juce::Path letters;
    glyphs.createPath (letters);
    letters.applyTransform (juce::AffineTransform::translation (-box.getX(), 0.0f).scaled (squeeze, 1.0f).translated (picture.x (left), picture.y (middle + high * 0.5f)));
    p.g.setColour (white);
    p.g.strokePath (letters, juce::PathStrokeType (1.2f));
    const float end = left + squeeze * box.getWidth() / picture.scaleX; // a long name pushes the line beside it along
    p.say (subtitle, std::max (365.0f, end + 25.0f), 138, 13.5f, Face::square, white, 1);
}

void paintLeft (const Printer& p)
{
    p.title ("PAN", 536, 174, 95, 978);
    p.title ("TOMS", 536, 470, 445, 627);
    p.title ("ASSIGNABLE VOICE CONTROLS", 536, 489, 95, 978);
    static constexpr const char* cards[8] = { "BASS", "SNARE", "HI-HAT", "", "", "CYMBAL", "PERC 1", "PERC 2" };
    static constexpr const char* pads[3][8] = { { "1", "1", "CLOSED", "1", "4", "RIDE 1", "TAMB 1", "SHAKER 1" }, { "2", "2", "ACCENT", "2", "5", "RIDE 2", "TAMB 2", "SHAKER 2" },
                                                { "3", "3", "OPEN", "3", "6", "CRASH", "RIMSHOT", "CLAPS" } };
    for (int i = 0; i < 8; ++i)
    {
        p.label (cards[i], columnX (i), 470);
        for (int row = 0; row < 3; ++row)
            p.label (pads[row][i], columnX (i), padRows[(size_t) row] + 57.0f);
    }
}

void paintRight (const Printer& p)
{
    p.title ("ANALOG FILTER", 1408, 174, 1312, 1499);
    p.title ("WAVE DESIGNER", 1408, 285, 1312, 1511);
    p.title ("EDIT", 1274, 489, 1077, 1470);
    p.title ("MODE", 1708, 489, 1512, 1905);
    struct Label { const char* text; float px, py; };
    for (const auto& l : { Label { "TEMPO", 1111, 174 }, { "CUTOFF", 1270, 174 }, { "RESONANCE", 1564, 174 }, { "METRONOME VOL", 1741, 174 }, { "MASTER", 1871, 174 },
                           { "ATTACK", 1270, 285 }, { "SUSTAIN", 1564, 285 }, { "INPUT", 1722, 285 }, { "PHONES", 1871, 285 } })
        p.label (l.text, l.px, l.py);
    p.say ("SIG", 1367, 303, 9.5f, Face::square);
    p.say ("REC", 1797, 303, 9.5f, Face::square);
    static constexpr const char* functions[8] = { "MIDI", "USB", "SYNC", "RAND", "STEP RPT", "NOTE RPT", "AUTO FILL", "TRIGGER" };
    for (int i = 0; i < 8; ++i)
        p.label (functions[i], keyColumnX (i), 396);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& subtitle)
{
    const Printer p (g);
    paintLines (p);
    paintName (p, title, subtitle);
    p.mark (1796, 114);
    paintLeft (p);
    paintRight (p);
}
} // namespace omega::bmx::print
