#include "UI/LmDrumPrint.h"

namespace omega::lmdrum::print
{
namespace
{
using omega::ui::Face;
constexpr float thick = 1.7f, thin = 1.2f;
constexpr float small = 10.6f, large = 11.8f; // capitals

struct Printer : omega::ui::PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, orange) {}

    void label (const char* text, float px, float py) const { say (text, px, py, small, Face::narrowBold); }
    void title (const char* text, float px, float py, float l, float r) const { heading (text, px, py, l, r, large, Face::narrowBold, thick); }
    void bracket (const char* text, float px, float py, float l, float r, float drop) const { heading (text, px, py, l, r, large, Face::narrowBold, thin, drop); }
    void group (float l, float t, float r, float b) const { frame (l, t, r, b, 3.0f, orange, thick); }

    void marks (float px, float py) const // round a knob, long and short in turn
    {
        const auto c = map.at (px, py);
        g.setColour (juce::Colour (0xffb9a08c));
        for (int i = -15; i <= 15; ++i)
        {
            const float a = juce::MathConstants<float>::pi * (float) i / 18.0f;
            const juce::Point<float> out (std::sin (a), -std::cos (a));
            g.drawLine ({ c + out * (i % 2 == 0 ? 18.5f : 18.5f), c + out * (i % 2 == 0 ? 24.0f : 21.5f) }, 0.9f);
        }
    }
};

void paintName (const Printer& p, const juce::String& title, const juce::String& subtitle)
{
    constexpr float left = 130.0f, right = 400.0f, middle = 118.0f, capitals = 62.0f;
    auto glyphs = p.lineOf (title, capitals, Face::serifUpright);
    // Set close, as the original's.
    for (int i = 1; i < glyphs.getNumGlyphs(); ++i)
        glyphs.moveRangeOfGlyphs (i, -1, -1.6f, 0.0f);
    const float room = picture.x (right) - picture.x (left), width = glyphs.getBoundingBox (0, -1, true).getWidth();
    const float squeeze = juce::jlimit (0.5f, 1.25f, room / width);
    const auto place = juce::AffineTransform::scale (squeeze, 1.0f).translated (picture.x (left), picture.y (middle + capitals * 0.5f));

    // Solid until a capital follows a small letter.
    int solid = title.length();
    for (int i = 1; i < title.length(); ++i)
        if (juce::CharacterFunctions::isLowerCase (title[i - 1]) && juce::CharacterFunctions::isUpperCase (title[i]))
        {
            solid = i;
            break;
        }
    p.g.setColour (orange);
    for (int i = 0; i < glyphs.getNumGlyphs(); ++i)
    {
        juce::Path letter;
        glyphs.getGlyph (i).createPath (letter);
        letter.applyTransform (place);
        if (i < solid)
            p.g.fillPath (letter);
        else
            p.g.strokePath (letter, juce::PathStrokeType (1.2f));
    }
    const float end = left + squeeze * width / picture.scaleX; // a long name pushes the line beside it along
    p.say (subtitle, std::max (432.0f, end + 25.0f), 139, 13.5f, Face::narrow, orange, 1);
}

void paintLeft (const Printer& p)
{
    p.group (56, 167, 877, 269);
    p.group (56, 286, 877, 385);
    p.group (893, 167, 1017, 385);
    p.group (56, 403, 1017, 698);
    p.group (56, 715, 1017, 1031);

    struct Label { const char* text; float px, py; };
    for (const auto& l : { Label { "MIDI", 118, 183 }, { "USB", 217, 183 }, { "SYNC", 316, 183 }, { "RAND", 415, 183 }, { "STEP", 516, 181 }, { "REPEAT", 516, 197 },
                           { "NOTE", 615, 181 }, { "REPEAT", 615, 197 }, { "AUTO", 715, 181 }, { "FILL", 715, 197 }, { "TRIGGER", 814, 183 }, { "RATE", 955, 205 } })
        p.label (l.text, l.px, l.py);
    p.title ("EDIT", 266, 302, 83, 450);
    p.title ("MODE", 665, 302, 482, 848);
    p.say ("TEMPO", 955, 183, large, Face::narrowBold);

    // The pads' sounds. Over the upper row, what they play while PERCUSSION is lit.
    p.bracket ("CABASA", 186, 734, 82, 291, 12);
    p.bracket ("TAMBOURINE", 420, 734, 315, 524, 12);
    p.bracket ("CONGAS", 652, 734, 548, 757, 12);
    p.bracket ("HI HAT", 186, 880, 82, 407, -12);
    p.bracket ("TOMS", 536, 880, 431, 757, -12);
    p.bracket ("RIDE", 885, 880, 781, 990, -12);
    p.bracket ("SNARE", 303, 1012, 82, 524, -12);
    p.bracket ("BASS", 652, 1012, 548, 757, -12);
    static constexpr const char* rows[3][8] = { { "1", "2", "1", "2", "HI", "LO", "COWBELL", "CLAPS" }, { "1", "2", "OPEN", "HI", "MID", "LO", "1", "2" },
                                                { "SIDESTICK", "1", "2", "3", "1", "2", "CRASH", "PERCUSSION" } };
    constexpr float heights[] = { 747, 867, 999 };
    for (int row = 0; row < 3; ++row)
        for (int i = 0; i < 8; ++i)
            p.label (rows[row][i], padX (i), heights[row]);

    juce::Path tail; // from the percussion light to its key
    tail.startNewSubPath (picture.at (1003, 737));
    tail.lineTo (picture.at (1003, 933));
    tail.quadraticTo (picture.at (1003, 938), picture.at (997, 938));
    p.g.setColour (orange);
    p.g.strokePath (tail, juce::PathStrokeType (thin));
}

void paintRight (const Printer& p)
{
    p.group (1041, 167, 1679, 303);
    p.group (1695, 167, 1944, 303);
    p.group (1041, 321, 1944, 465);
    p.group (1041, 482, 1944, 1031);

    p.title ("WAVE DESIGNER", 1187, 183, 1067, 1308);
    p.title ("ANALOG FILTER", 1495, 183, 1332, 1653);
    p.title ("VOLUME", 1817, 183, 1720, 1918);
    p.title ("TUNE", 1492, 337, 1067, 1918);
    p.title ("VOICE SELECT", 1492, 644, 1069, 1916);
    p.title ("DRUMS", 1297, 766, 1069, 1527);
    p.title ("PERCUSSION", 1714, 766, 1570, 1861);
    p.title ("MIXER", 1492, 1015, 1069, 1917);

    struct Label { const char* text; float px, py; };
    for (const auto& l : { Label { "ATTACK", 1102, 205 }, { "SIG", 1187, 216 }, { "SUSTAIN", 1272, 205 }, { "CUTOFF", 1367, 205 }, { "RESONANCE", 1622, 205 },
                           { "INPUT", 1751, 205 }, { "REC", 1817, 216 }, { "MASTER", 1882, 205 }, { "SNARE", 1102, 445 }, { "HI", 1233, 432 }, { "MID", 1362, 430 },
                           { "LO", 1492, 432 }, { "HI", 1622, 432 }, { "LO", 1752, 432 }, { "HI HAT", 1882, 432 }, { "DECAY", 1882, 447 },
                           { "LEFT", 1102.5f, 522 }, { "RIGHT", 1102.5f, 607 }, { "LEFT", 1882, 522 }, { "RIGHT", 1882, 607 } })
        p.label (l.text, l.px, l.py);
    p.bracket ("TOMS", 1362, 449, 1211, 1514, -10);
    p.bracket ("CONGAS", 1687, 449, 1601, 1773, -10);
    p.bracket ("TOMS", 1353, 721, 1282, 1425, 14);
    p.bracket ("CONGA", 1714, 721, 1671, 1759, 14);
    static constexpr const char* names[16] = { "BASS", "SNARE", "SIDESTICK", "HI HAT", "HI", "MID", "LO", "RIDE", "CRASH", "CABASA", "TAMB", "HI", "LO", "COWBELL", "CLAPS", "CLICK" };
    for (int i = 0; i < 16; ++i)
        p.say (names[i], sliderX (i), 740, 9.8f, Face::narrowBold);

    for (const float x : { 1102.0f, 1272.0f, 1367.0f, 1622.0f, 1751.0f, 1882.0f })
        p.marks (x, 253);
    for (const float x : { 1102.0f, 1233.0f, 1362.0f, 1492.0f, 1622.0f, 1752.0f, 1882.0f })
        p.marks (x, 385);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& subtitle)
{
    const Printer p (g);
    paintName (p, title, subtitle);
    p.mark (1820, 114);
    paintLeft (p);
    paintRight (p);
}
} // namespace omega::lmdrum::print
