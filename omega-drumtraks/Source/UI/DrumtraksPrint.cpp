#include "UI/DrumtraksPrint.h"

#include <vector>

namespace omega::drumtraks::print
{
namespace
{
using namespace omega::ui;

// The name is written with a broad pen held almost level: upright strokes are thick, level ones thin. A letter is the
// path of the pen, in units of which a small letter is 92 high, up from its baseline.
struct Curve { float x0, y0, x1, y1, x2, y2, x3, y3; };
struct Letter { char name; float advance; std::vector<Curve> strokes; };
constexpr Curve straight (float x0, float y0, float x1, float y1) { return { x0, y0, x0 + (x1 - x0) / 3, y0 + (y1 - y0) / 3, x1 - (x1 - x0) / 3, y1 - (y1 - y0) / 3, x1, y1 }; }

const std::vector<Letter>& letters()
{
    static const std::vector<Letter> all {
        { 'd', 160, { { 128, 82, 75, 96, 15, 80, 15, 42 }, { 15, 42, 15, 6, 60, -4, 128, 14 }, straight (127, 134, 129, 4) } },
        { 'r', 148, { straight (15, 90, 15, 2), { 15, 76, 45, 92, 112, 98, 112, 68 }, { 112, 68, 112, 48, 75, 43, 42, 43 }, { 52, 44, 75, 26, 95, 8, 132, 3 } } },
        { 'u', 152, { straight (2, 86, 70, 86), { 40, 86, 12, 70, 12, 50, 14, 32 }, { 14, 32, 18, 4, 60, -6, 108, 16 }, straight (110, 90, 112, 2) } },
        { 'm', 262, { straight (15, 90, 15, 2), { 18, 74, 50, 98, 100, 98, 102, 72 }, straight (102, 76, 98, 2), { 102, 74, 150, 98, 226, 96, 226, 58 }, { 226, 58, 226, 30, 200, 14, 150, 3 }, straight (150, 3, 236, 3) } },
        { 't', 124, { { 2, 82, 30, 92, 70, 84, 104, 90 }, { 74, 110, 45, 84, 24, 58, 26, 28 }, { 26, 28, 28, -2, 66, -4, 108, 9 } } },
        { 'a', 160, { { 128, 82, 75, 96, 15, 80, 15, 42 }, { 15, 42, 15, 6, 60, -4, 128, 14 }, straight (129, 92, 131, 3) } },
        { 'k', 144, { straight (15, 132, 15, 2), { 118, 92, 90, 80, 60, 58, 24, 46 }, { 46, 54, 66, 32, 88, 8, 126, 3 } } },
        { 's', 112, { { 98, 82, 60, 98, 14, 92, 14, 68 }, { 14, 68, 14, 42, 94, 54, 94, 26 }, { 94, 26, 94, -4, 44, -4, 4, 9 } } } };
    return all;
}

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}
    void word (const juce::String& s, float px, float py, float capitals = 7.0f, int align = 0) const { say (s, px, py, capitals, Face::wide, ink, align); }
    void thin (std::initializer_list<juce::Point<float>> points) const { line (points, ink, 1.0f); }
    void groups() const;
    void functions() const;
    void scale (float px, float py) const;
    void name (const juce::String& title) const;
};

void Printer::groups() const
{
    word ("CASSETTE", 357, 354);
    word ("SAVE", 322, 437);
    word ("LOAD", 388, 437);
    word ("TEMPO", 354, 490);
    word ("SLOWER", 320, 571);
    word ("FASTER", 386, 571);
    word ("METRONOME", masterX, 433);
    word ("VOLUME", masterX, 453);
    word ("MASTER", masterX, 562);
    word ("VOLUME", masterX, 581);

    word ("VOLUME", volumeX, 722);
    word ("TUNING", tuningX, 722);
    word ("RUN/STOP", runX, 836);
    word ("ACCENT", accentX, 836);
    static constexpr const char* names[] = { "BASS", "SNARE", "RIM", "TOM1", "TOM2", "CRASH", "RIDE", "CLOSED", "OPEN", "CLAPS", "TAMB", "COWBELL", "CABASA" };
    for (size_t i = 0; i < drumKeys.size(); ++i)
        word (names[i], drumKeys[i], 836);
    for (const auto& [x, s] : { std::pair { 543.0f, "CH  1" }, std::pair { 642.0f, "CH  2" }, std::pair { 774.0f, "CH  3" }, std::pair { 906.5f, "CH  4" }, std::pair { 1040.5f, "CH  5" }, std::pair { 1244.0f, "CH  6" } })
        word (s, x, 693, 8.6f);

    // What belongs to two controls hangs between them.
    const auto bracket = [this] (const char* s, float l, float r, float py, float half)
    {
        const float middle = (l + r) * 0.5f;
        thin ({ { l, py - 10 }, { l, py }, { middle - half, py } });
        thin ({ { middle + half, py }, { r, py }, { r, py - 10 } });
        word (s, middle, py);
    };
    bracket ("PER  INSTRUMENT", volumeX, tuningX, 737, 50);
    bracket ("CYMBAL", 874, 940, 852, 24);
    bracket ("HI  HAT", 1008, 1075, 852, 21);
}

void Printer::functions() const
{
    word ("SELECT   SONG   FUNCTIONS", 522, 380, 7.2f, 1);
    word ("SELECT   PATTERN   FUNCTIONS", 1005, 380, 7.2f, 1);
    static constexpr const char* names[] = { "SONG#", "ERASE  SONG", "COPY / APPEND  TO", "BUILD  MODE", "PATTERN#", "VOL  CHANGE", "TEMPO  CHANGE", "INSERT", "DELETE",
                                             "PATTERN#", "RECORD  MODE", "ERASE  INSTRUMENT", "ERROR  CORRECT", "SWING%", "TIME  SIGNATURE", "#  OF  MEASURES", "ERASE  PATTERN", "COPY / APPEND  TO" };
    for (size_t i = 0; i < lampRows.size(); ++i)
        word (names[i], i < 4 ? 538.0f : i < 9 ? 566.0f : i == 11 || i == 12 ? 1051.0f : 1024.0f, lampRows[i], 6.4f, 1);
    word ("ENTER", 597, 537, 7.0f, 1);

    // Those further in belong to the one they hang from.
    thin ({ { songLamps, 448 }, { songLamps, 537 }, { 549, 537 } });
    for (size_t i = 4; i < 9; ++i)
        thin ({ { songLamps, lampRows[i] }, { songSubLamps - 5, lampRows[i] } });
    thin ({ { patternLamps, 423 }, { patternLamps, lampRows[12] }, { patternSubLamps - 5, lampRows[12] } });
    thin ({ { patternLamps, lampRows[11] }, { patternSubLamps - 5, lampRows[11] } });
}

// 0 to 10 round a knob.
void Printer::scale (float px, float py) const
{
    const auto c = map.at (px, py);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = (210.0f + 30.0f * (float) i) * juce::MathConstants<float>::pi / 180.0f;
        const juce::Point<float> out (std::sin (a), -std::cos (a));
        g.setColour (ink);
        g.drawLine ({ c + out * 26.5f, c + out * 31.0f }, 1.1f);
        const auto at = c + out * 39.0f;
        say (juce::String (i), map.left + (at.x - (float) size::cheek) / map.scaleX, map.top + at.y / map.scaleY, 6.4f, Face::wide);
    }
}

void Printer::name (const juce::String& title) const
{
    constexpr float from = 1128, to = 1378, baseline = 641;
    // Another name, with letters this hand has not written, is set in type.
    float length = 0.0f;
    std::vector<const Letter*> text;
    for (const auto c : title)
        for (const auto& l : letters())
            if ((juce::juce_wchar) l.name == c)
            {
                text.push_back (&l);
                length += l.advance;
            }
    if (text.empty() || (int) text.size() != title.length())
        return say (title, to, baseline - 9, 15.0f, Face::serifBold, ink, -1);

    const float scaleX = juce::jmin (0.1937f, (to - from) * map.scaleX / length);
    juce::Path pen;
    const auto sweep = [&pen] (juce::Point<float> a, juce::Point<float> b, juce::Point<float> nib)
    {
        // Every piece goes round the same way, or two that overlap would cancel.
        const auto along = b - a;
        const auto n = along.x * nib.y - along.y * nib.x > 0.0f ? nib : -nib;
        pen.addQuadrilateral (a.x - n.x, a.y - n.y, b.x - n.x, b.y - n.y, b.x + n.x, b.y + n.y, a.x + n.x, a.y + n.y);
    };
    float x = map.x (to) - length * scaleX;
    for (const auto* l : text)
    {
        for (const auto& s : l->strokes)
        {
            const auto place = [&] (float t)
            {
                const float u = 1.0f - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
                return juce::Point<float> (x + scaleX * (a * s.x0 + b * s.x1 + c * s.x2 + d * s.x3), map.y (baseline) - 0.185f * (a * s.y0 + b * s.y1 + c * s.y2 + d * s.y3));
            };
            constexpr int pieces = 24;
            for (int i = 0; i < pieces; ++i)
                sweep (place ((float) i / pieces), place ((float) (i + 1) / pieces), { 2.55f, -0.85f });
        }
        x += l->advance * scaleX;
    }
    g.setColour (ink);
    g.fillPath (pen);
    g.strokePath (pen, juce::PathStrokeType (0.35f));
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title)
{
    const Printer p (g);
    p.groups();
    p.functions();
    p.scale (masterX, metronomeY);
    p.scale (masterX, masterY);
    p.name (title);
    p.mark (326, 626);
}
} // namespace omega::drumtraks::print
