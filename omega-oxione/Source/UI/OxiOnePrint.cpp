#include "UI/OxiOnePrint.h"

namespace omega::oxione
{
using namespace omega::ui;

place::KeySpot place::of (Key k)
{
    if (k >= keySeq1)
        return { 817, 554 + 71.3f * (float) (k - keySeq1), 43, 43, true };
    const auto side = [] (float x, float y, bool frame) { return KeySpot { x, y, 68, 41, frame }; };
    const auto small = [] (float x, float y) { return KeySpot { x, y, 65, 33, false }; };
    switch (k)
    {
        case keyBack:     return side (302, 755, true);
        case keyArranger: return side (302, 828, false);
        case keyKeyboard: return side (302, 901, false);
        case keyArp:      return side (302, 974, false);
        case keyShift:    return side (302, 1052, true);
        case keyPerf:     return side (711, 755, true);
        case keyMod:      return side (711, 828, false);
        case keyGen:      return side (711, 901, false);
        case keyFlow:     return side (711, 974, false);
        case keyMute:     return side (711, 1052, true);
        case keyLoad:     return small (409, 749);
        case keyCopy:     return small (507, 749);
        case keyUndo:     return small (604, 749);
        case keySave:     return small (409, 807);
        case keyPaste:    return small (507, 807);
        case keyRandom:   return small (604, 807);
        case keyInit:     return small (409, 867);
        case keyPage:     return small (507, 867);
        case keyLfo:      return small (604, 867);
        case keyEnd:      return small (409, 923);
        case keyTrack:    return small (507, 923);
        case keyStep:     return small (604, 923);
        case key16:       return { 400, 980, 43, 27, false };
        case key32:       return { 473, 980, 43, 27, false };
        case key48:       return { 545, 980, 43, 27, false };
        case key64:       return { 616, 980, 43, 27, false };
        case keyStop:     return { 411, 1050, 65, 43, false };
        case keyRec:      return { 507, 1050, 65, 43, false };
        default:          return { 604, 1050, 65, 43, false };
    }
}

namespace
{
const juce::Colour white (0xffe4e8ea), soft (0xff9aa3a8);

using Points = std::initializer_list<juce::Point<float>>;
void stroke (juce::Graphics& g, juce::Point<float> c, Points points, float thick = 1.5f, bool closed = false)
{
    juce::Path line;
    line.startNewSubPath (c + *points.begin());
    for (const auto& q : points)
        line.lineTo (c + q);
    if (closed)
        line.closeSubPath();
    g.strokePath (line, juce::PathStrokeType (thick, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
}
void fill (juce::Graphics& g, juce::Point<float> c, Points points)
{
    juce::Path p;
    p.startNewSubPath (c + *points.begin());
    for (const auto& q : points)
        p.lineTo (c + q);
    p.closeSubPath();
    g.fillPath (p);
}
juce::Rectangle<float> box (juce::Point<float> c, float w, float h) { return juce::Rectangle<float> (w, h).withCentre (c); }

// A lit square with something cut out of it, as the second signs of the small keys are.
void badge (juce::Graphics& g, juce::Point<float> c, float size, juce::Colour colour)
{
    g.setColour (colour);
    g.fillRoundedRectangle (box (c, size, size), 1.5f);
    g.setColour (juce::Colour (0xff10151a));
}
} // namespace

void drawSigns (juce::Graphics& g, juce::Rectangle<float> face, Key k, juce::Colour sign, juce::Colour second)
{
    const PanelPrinter p (g, { (float) size::cheek, 0.0f, 1.0f, 1.0f }, sign);
    const auto c = face.getCentre();
    const auto say = [&] (const char* text, float x, float y, float capitals, juce::Colour colour) { p.say (text, c.x + x, c.y + y, capitals, Face::medium, colour); };
    const auto two = [&] (const char* above, const char* below, float up = 0.0f) { say (above, 0, -6.0f + up, 9.0f, sign); say (below, 0, 7.5f + up, 6.6f, second); };
    const auto at = [c] (float x, float y) { return c.translated (x, y); };
    const auto underline = [&] (float y, float wide) { g.setColour (second); g.fillRect (box (at (0, y), wide, 2.0f)); };

    if (k >= keySeq1)
    {
        say (juce::String (k - keySeq1 + 1).toRawUTF8(), 0, -1.5f, 13.0f, sign);
        underline (11.0f, 20.0f);
        return;
    }
    g.setColour (sign);
    switch (k)
    {
        case keyBack:  two ("BACK", "config"); break;
        case keyPerf:  two ("PERF", "project"); break;
        case keyMod:   two ("MOD", "ext mod"); break;
        case keyGen:   two ("GEN", "cv gate"); break;
        case keyFlow:  two ("FLOW", "groove"); break;
        case keyMute:  two ("MUTE", "nudge"); break;
        case keyShift: say ("SHIFT", 0, 0, 10.0f, sign); break;
        case keyPage:  two ("Page", "expand", 0.0f); break;
        case keyLfo:   two ("LFO", "condense"); break;
        case keyTrack: two ("Track", "follow"); break;
        case keyStep:  two ("Step", "chord"); break;
        case keyArranger: // bricks
            for (int row = 0; row < 3; ++row)
                for (int i = 0; i < 3; ++i)
                {
                    const float edges[2][4] = { { -17, -5, 6, 17 }, { -17, -10, 9, 17 } };
                    const auto& e = edges[row & 1];
                    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (c.x + e[i] + 0.7f, c.y - 13.0f + (float) row * 7.6f, c.x + e[i + 1] - 0.7f, c.y - 6.8f + (float) row * 7.6f));
                }
            underline (14.0f, 34.0f);
            break;
        case keyKeyboard:
            g.drawRoundedRectangle (box (at (0, -5), 35, 17), 1.5f, 1.4f);
            for (const float x : { -9.0f, 0.0f, 9.0f })
                g.fillRect (box (at (x, -7.5f), 5.0f, 12.0f));
            say ("preview", 0, 12.0f, 6.6f, second);
            break;
        case keyArp:
            g.drawRoundedRectangle (box (at (0, -5), 35, 19), 1.5f, 1.4f);
            for (const auto& q : { juce::Point<float> (-11, 0), { -4, -7 }, { 3, -3 }, { 10, 0 } })
                g.fillRect (box (at (q.x, q.y - 2.0f), 4.4f, 4.4f));
            say ("hold", 0, 12.0f, 6.6f, second);
            break;
        case keyLoad:
            stroke (g, at (0, -2), { { -11, 7 }, { -11, -7 }, { -3, -7 }, { 0, -4 }, { 11, -4 }, { 11, 7 } }, 1.7f, true);
            underline (11.0f, 24.0f);
            break;
        case keySave:
            stroke (g, at (0, -2), { { -9, 8 }, { -9, -8 }, { 6, -8 }, { 9, -5 }, { 9, 8 } }, 1.7f, true);
            g.fillRect (box (at (-0.5f, -7.0f), 8, 5));
            g.drawRect (box (at (0, 2.5f), 9, 6), 1.4f);
            underline (11.0f, 24.0f);
            break;
        case keyCopy:
            g.drawRoundedRectangle (box (at (-15, -2), 10, 13), 1.5f, 1.5f);
            stroke (g, at (-15, -2), { { -2, 9 }, { 8, 9 }, { 8, -4 } }, 1.5f);
            badge (g, at (12, 0), 19, second);
            g.drawRect (box (at (10, -1), 7, 10), 1.3f);
            stroke (g, at (12, 0), { { -2, 6.5f }, { 5, 6.5f }, { 5, -4 } }, 1.3f);
            break;
        case keyPaste:
            g.drawRoundedRectangle (box (at (-14, 0.5f), 14, 17), 1.5f, 1.5f);
            g.fillRect (box (at (-14, -7.5f), 7, 4));
            badge (g, at (12, 0), 19, second);
            stroke (g, at (12, 0), { { -5, -5 }, { 5, 5 } }, 1.7f);
            stroke (g, at (12, 0), { { -5, 5 }, { 5, -5 } }, 1.7f);
            break;
        case keyUndo:
            for (const float way : { 1.0f, -1.0f }) // back, and round again
            {
                g.setColour (way > 0 ? sign : second);
                juce::Path arc;
                const float from = way > 0 ? -1.25f : juce::MathConstants<float>::pi - 1.25f;
                arc.addCentredArc (c.x, c.y, 9.0f, 9.0f, 0.0f, from, from + 2.2f, true);
                g.strokePath (arc, juce::PathStrokeType (1.8f));
                const auto tip = c + juce::Point<float> (9.0f * std::sin (from), -9.0f * std::cos (from));
                fill (g, tip, { { -5.0f * way, -3.5f * way }, { 3.5f * way, -2.5f * way }, { -2.0f * way, 5.0f * way } });
            }
            break;
        case keyRandom:
            g.drawRoundedRectangle (box (at (-13, 0), 17, 17), 2.0f, 1.5f);
            for (const auto& q : { juce::Point<float> (-4, -4), { 4, 4 }, { 0, 0 } })
                g.fillEllipse (box (at (-13 + q.x, q.y), 3.2f, 3.2f));
            g.setColour (second);
            for (const float way : { 1.0f, -1.0f })
            {
                stroke (g, at (13, 0), { { -9, -5 * way }, { -5, -5 * way }, { 3, 5 * way }, { 6, 5 * way } }, 1.7f);
                fill (g, at (22, 5 * way), { { 0, 0 }, { -5, -3.5f }, { -5, 3.5f } });
            }
            break;
        case keyInit:
        case keyEnd:
            say (k == keyInit ? "Init" : "End", -12, 0, 9.0f, sign);
            badge (g, at (16, 0), 16, second);
            say (k == keyInit ? "x2" : "/2", 16, 0, 7.0f, juce::Colour (0xff10151a));
            break;
        case key16: case key32: case key48: case key64:
        {
            const int which = k - key16;
            say (juce::String (16 * (which + 1)).toRawUTF8(), -9, 0, 8.2f, sign);
            badge (g, at (12, 0), 11, second);
            if (which == 0)      fill (g, at (12, 0), { { 3, -3.5f }, { 3, 3.5f }, { -3.5f, 0 } });
            else if (which == 1) fill (g, at (12, 0), { { -3.5f, 3 }, { 3.5f, 3 }, { 0, -3.5f } });
            else if (which == 2) fill (g, at (12, 0), { { -3.5f, -3 }, { 3.5f, -3 }, { 0, 3.5f } });
            else                 fill (g, at (12, 0), { { -3, -3.5f }, { -3, 3.5f }, { 3.5f, 0 } });
            break;
        }
        case keyStop:
            g.fillRect (box (at (0, -1), 15, 15));
            say ("sync", 17, 13, 6.4f, second);
            break;
        case keyRec: g.fillEllipse (box (at (0, -1), 19, 19)); break;
        case keyPlay:
            g.fillRect (box (at (-7, -1), 2.4f, 16));
            stroke (g, at (3, -1), { { -5, -7 }, { 7, 0 }, { -5, 7 } }, 2.0f, true);
            say ("tap", 18, 13, 6.4f, second);
            break;
        default: break;
    }
}

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, white);
    const PanelPrinter own (g, { (float) size::cheek, 0.0f, 1.0f, 1.0f }, white); // in the panel's own pixels

    // ---- The back edge: the sockets, by kind
    using namespace place;
    const auto group = [&] (const char* name, float first, float last) { own.heading (name, (first + last) * 0.5f, 20.0f, first - 24.0f, last + 24.0f, 8.5f, Face::medium, 1.2f, 8.0f); };
    group ("CLOCK", clockJacks[0], clockJacks[1]);
    group ("CV IN", cvInJacks[0], cvInJacks[1]);
    group ("CV OUT", cvJack, cvJack + 7 * jackStep);
    group ("GATE OUT", gateJack, gateJack + 7 * jackStep);
    const auto name = [&] (const juce::String& text, float x) { own.say (text, x, 112.0f, 8.5f, Face::medium, white); };
    name ("IN", clockJacks[0]);
    name ("OUT", clockJacks[1]);
    for (int i = 0; i < 2; ++i)
        name (juce::String (i + 1), cvInJacks[i]);
    for (int i = 0; i < 8; ++i)
    {
        name (juce::String (i + 1), cvJack + (float) i * jackStep);
        name (juce::String (i + 1), gateJack + (float) i * jackStep);
    }

    // ---- The name, where the original has its maker's
    p.say (title, 312, 527, 17.0f, Face::square, white);
    p.mark (312, 568);

    // ---- The screen's dark glass
    const auto glass = p.map.box (385, 507, 633, 624);
    g.setGradientFill ({ juce::Colour (0xff101318), glass.getTopLeft(), juce::Colour (0xff030405), glass.getCentre(), false });
    g.fillRoundedRectangle (glass, 5.0f);
    g.setColour (juce::Colour (0xff2b3036));
    g.drawRoundedRectangle (glass, 5.0f, 0.8f);

    // ---- The knobs, joined by a line; and round the keys that belong together, brackets
    for (int i = 0; i < 3; ++i)
        p.line ({ { knobs[i] + 52, knobRow }, { knobs[i + 1] - 45, knobRow } }, white, 1.1f);
    const auto brackets = [&p] (float l, float t, float r, float b)
    {
        constexpr float arm = 8.0f;
        for (const float x : { l, r })
            for (const float y : { t, b })
            {
                const float in = x == l ? arm : -arm, down = y == t ? arm : -arm;
                p.line ({ { x, y + down }, { x, y }, { x + in, y } }, white, 1.2f);
            }
    };
    brackets (371, 726, 649, 834);
    brackets (371, 843, 649, 949);
    brackets (261, 799, 353, 1003);
    brackets (668, 726, 759, 1003);
    for (const float x : { 436.0f, 509.0f, 580.5f }) // 16 - 32 - 48 - 64
        p.line ({ { x - 4, 980 }, { x + 4, 980 } }, white, 1.4f);
    p.frame (371, 1020, 650, 1083, 7.0f, white, 1.4f);

    // ---- The grid: its quarters, the sockets' halves, and the names of the notes
    const auto column = [] (float n) { return picture.left + ((float) gridLeft - (float) size::cheek + n * (float) gridWidth / 16.0f) / picture.scaleX; };
    const auto row = [] (float n) { return picture.top + ((float) gridTop + n * (float) gridHeight / 8.0f) / picture.scaleY; };
    for (const float y : { 2.0f, 4.0f, 6.0f })
    {
        const float at = row (y), left = column (0.0f), right = column (16.0f);
        p.line ({ { left - 1, at - 8 }, { left - 1, at + 8 } }, white, 1.3f);
        p.line ({ { left - 1, at }, { left + 11, at } }, white, 1.3f);
        p.line ({ { right - 11, at }, { right, at } }, white, 1.3f);
        for (const float x : { 4.0f, 8.0f, 12.0f })
        {
            p.line ({ { column (x) - 6, at }, { column (x) + 6, at } }, white, 1.3f);
            if (y == 4.0f)
                p.line ({ { column (x), at - 7 }, { column (x), at + 7 } }, white, 1.3f);
        }
    }
    const float middle = column (8.0f);
    p.line ({ { middle, 509 }, { middle, 536 } }, white, 1.2f);
    p.say ("cv", middle - 7, 515, 8.5f, Face::medium, white, -1);
    p.say ("gate", middle + 7, 515, 8.5f, Face::medium, white, 1);
    constexpr const char* notes[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i)
    {
        const float x = column ((float) i + 0.5f), y = 1091;
        const bool black = notes[i][1] != 0;
        if (black)
            p.solid (x - 9.5f, y - 7.0f, x + 9.5f, y + 7.0f, 2.0f, soft);
        p.say (notes[i], x, y, black ? 7.4f : 8.2f, Face::medium, black ? juce::Colour (0xff0c1014) : white);
    }
}
} // namespace omega::oxione
