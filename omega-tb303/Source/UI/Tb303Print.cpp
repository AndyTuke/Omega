#include "UI/Tb303Print.h"

#include <algorithm>

namespace omega::tb303::print
{
namespace
{
using namespace omega::ui;

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}
    juce::Point<float> at (float px, float py) const { return map.at (px, py); }

    void word (const juce::String& s, float px, float py, float capitals = 11.6f, juce::Colour c = print::ink) const { say (s, px, py, capitals, Face::wideThin, c); }
    void path (std::initializer_list<juce::Point<float>> places, juce::Colour c = print::ink, float thick = 1.2f) const
    {
        juce::Path q;
        bool first = true;
        for (const auto& p : places)
        {
            first ? q.startNewSubPath (at (p.x, p.y)) : q.lineTo (at (p.x, p.y));
            first = false;
        }
        g.setColour (c);
        g.strokePath (q, juce::PathStrokeType (thick));
    }
    void tag (const juce::String& s, float px, float py, float w, float h = 17.0f, float capitals = 11.0f) const
    {
        solid (px - w * 0.5f, py - h * 0.5f, px + w * 0.5f, py + h * 0.5f, 1.5f, ink);
        word (s, px, py, capitals, paper);
    }
    void around (float px, float py, bool big) const // marks round a knob, the big ones' closer together
    {
        const auto middle = at (px, py);
        const int most = big ? 10 : 5;
        for (int i = -most; i <= most; ++i)
        {
            const float a = juce::MathConstants<float>::pi * (150.0f / (float) most) * (float) i / 180.0f;
            const juce::Point<float> out (std::sin (a), -std::cos (a));
            const float from = big ? 54.0f : 36.0f, reach = big ? (i % 2 == 0 ? 8.5f : 5.0f) : 5.0f;
            g.setColour (ink);
            g.drawLine ({ middle + out * from, middle + out * (from + reach) }, i == 0 && ! big ? 3.4f : 1.2f);
        }
    }
    void arrow (float px) const // to a socket at the back
    {
        const auto tip = at (px, 30);
        juce::Path a;
        a.addTriangle (tip.x, tip.y, tip.x - 5.2f, tip.y + 8.4f, tip.x + 5.2f, tip.y + 8.4f);
        g.setColour (ink);
        g.fillPath (a);
    }
    void note (const juce::String& signs, float px, float py, float high, juce::Colour c = print::ink) const
    {
        g.setColour (c);
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI Symbol", high, juce::Font::plain)));
        g.drawText (signs, juce::Rectangle<float> (60.0f, 40.0f).withCentre (at (px, py)), juce::Justification::centred, false);
    }

    // Round letters of one thick line, drawn for the words on the original; false if a letter is wanted that is not here.
    bool lettering (const juce::String& s, float px, float base) const
    {
        struct Letter { juce::juce_wchar sign; float wide; const char* line; }; // six units to a pixel of the picture, up is less
        static constexpr Letter letters[] = {
            { 'B', 275, "M20 0 V-172 Q20 -207 55 -207 H190 C245 -207 245 -115 190 -115 H58 M190 -115 C245 -115 245 -20 190 -20 H58" },
            { 'a', 250, "M150 -20 H84 C3 -20 3 -144 84 -144 H165 Q187 -144 187 -122 V-45 Q187 -20 215 -20" },
            { 's', 227, "M195 -142 H50 C8 -142 8 -82 50 -82 H150 C196 -82 196 -20 150 -20 H5" },
            { 'L', 243, "M20 -228 V-64 Q20 -20 64 -20 H208" },
            { 'i', 80, "M22 0 V-160 M19 -210 A3 3 0 1 0 25 -210 A3 3 0 1 0 19 -210" },
            { 'n', 230, "M20 0 V-84 C20 -144 60 -144 100 -144 C140 -144 183 -144 183 -84 V0" },
            { 'e', 200, "M180 -32 C160 -18 130 -20 100 -20 C5 -20 5 -140 100 -140 C160 -140 180 -110 180 -77 H45" },
            { ' ', 123, "" } };
        juce::Path all;
        float along = 0.0f;
        for (const auto sign : s)
        {
            const auto* letter = std::find_if (std::begin (letters), std::end (letters), [sign] (const Letter& l) { return l.sign == sign; });
            if (letter == std::end (letters))
                return false;
            all.addPath (juce::Drawable::parseSVGPath (letter->line), juce::AffineTransform::translation (along, 0.0f));
            along += letter->wide;
        }
        const auto from = at (px, base);
        const float size = (at (px + 1.0f, base).x - from.x) / 6.0f;
        g.setColour (ink);
        g.strokePath (all, juce::PathStrokeType (41.0f * size, juce::PathStrokeType::curved), juce::AffineTransform::scale (size).translated (from));
        return true;
    }

    void top (const juce::String& side) const;
    void middle (const juce::String& title, const juce::String& line) const;
    void ends() const;
    void keys() const;
    void timing() const;
};

void Printer::top (const juce::String& side) const
{
    static constexpr struct { float x; const char* name; } sockets[] = { { 90, "MIX IN" }, { 202, "WAVEFORM" }, { 335, "SYNC IN" }, { 1203, "CV" }, { 1275, "GATE" }, { 1358, "HEADPHONE" }, { 1452, "OUTPUT" }, { 1546, "DC 9V" } };
    for (const auto& s : sockets)
    {
        arrow (s.x);
        word (s.name, s.x, 54, 11.2f);
    }
    path ({ { 164, 30 }, { 176, 42 }, { 176, 30 }, { 188, 42 }, { 188, 30 } });
    path ({ { 214, 42 }, { 214, 30 }, { 224, 30 }, { 224, 42 }, { 234, 42 }, { 234, 30 }, { 243, 30 }, { 243, 42 } });
    for (const float x : { 422.0f, 1175.0f })
        path ({ { x, 32 }, { x, 150 } }, ink, 1.5f);

    static constexpr const char* names[] = { "TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD", "DECAY", "ACCENT" };
    for (size_t i = 0; i < smallKnobs.size(); ++i)
    {
        word (names[i], smallKnobs[i], 36, 11.2f);
        around (smallKnobs[i], smallRow, false);
    }
    mark (222, 114);
    if (! lettering (side, 1242.0f, 134.7f))
        squared (side, 1240, 102, 1240 + 34.6f * (float) side.length(), 134, ink);
}

void Printer::middle (const juce::String& title, const juce::String& words) const
{
    word ("TEMPO", tempoAt, 191);
    tag ("TRACK", 430, 191, 66, 19, 11.6f);
    word ("PATT. GROUP", 534, 191);
    word ("MODE", modeAt, 191);
    word ("VOLUME", volumeAt, 192);
    around (tempoAt, bigRow, true);
    around (volumeAt, bigRow, true);
    word ("SLOW", 183, 366, 9.2f);
    word ("FAST", 314, 366, 9.2f);
    word ("POWER SW OFF", 1330, 366, 9.2f);
    word ("MAX", 1500, 366, 9.2f);

    // The seven places of the first selector, two tracks to a group of patterns.
    for (const auto& t : groups)
        tag (t.name, t.x, t.y, 17, 14, 9.6f);
    const auto roman = [this] (const char* s, float px, float py) { say (s, px, py, 12.0f, Face::serifUpright, ink); };
    roman ("I", 386, 299);
    path ({ { 397, 281 }, { 386, 281 }, { 386, 288 } });
    path ({ { 397, 316 }, { 386, 316 }, { 386, 309 } });
    roman ("II", 429, 219);
    path ({ { 450, 220 }, { 440, 220 } });
    path ({ { 418, 220 }, { 405, 220 }, { 405, 246 }, { 414, 246 } });
    roman ("III", 563, 219);
    path ({ { 541, 220 }, { 549, 220 } });
    path ({ { 577, 220 }, { 586, 220 }, { 586, 246 }, { 574, 246 } });
    roman ("IV", 603, 299);
    path ({ { 591, 281 }, { 603, 281 }, { 603, 288 } });

    tag ("WRITE", 825, 246, 56);
    tag ("PLAY", 839, 280, 44);
    tag ("TRACK", 908, 263, 56);
    path ({ { 854, 246 }, { 872, 246 }, { 872, 280 }, { 862, 280 } });
    path ({ { 872, 263 }, { 880, 263 } });
    word ("PLAY", 839, 319, 11);
    word ("WRITE", 825, 351, 11);
    word ("PATTERN", 914, 336, 11);
    path ({ { 862, 319 }, { 870, 319 }, { 870, 351 }, { 851, 351 } });
    path ({ { 870, 336 }, { 878, 336 } });
    // A dot at each place of the two selectors.
    const auto places = [this] (float px, float first, float step, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            const float a = juce::MathConstants<float>::pi * (first + step * (float) i) / 180.0f;
            dot (at (px, bigRow) + juce::Point<float> (std::sin (a), -std::cos (a)) * 55.5f, 1.4f);
        }
    };
    places (groupAt, 255.0f, 30.0f, 7);
    places (modeAt, 45.0f, 30.0f, 4);

    say (title, 1297, 277, 31.0f, Face::wideThin, ink, -1);
    path ({ { 985, 300 }, { 1297, 300 } });
    say (words, 1297, 321, 22.0f, Face::wideThin, ink, -1);
}

// CLEAR and RUN/STOP on the left, BACK and WRITE/NEXT on the right.
void Printer::ends() const
{
    path ({ { 207, 428 }, { 207, 736 } });
    path ({ { 1447, 428 }, { 1447, 736 } });
    path ({ { 46, 549 }, { 201, 549 } });
    path ({ { 1453, 549 }, { 1606, 549 } });
    frame (51, 436, 91, 458, 0.0f, ink, 1.2f);
    say ("D.C.", 71, 447, 11, Face::serif, ink);
    frame (96, 436, 196, 458, 0.0f, ink, 1.2f);
    word ("BAR RESET", 146, 447, 10.4f);
    word ("PATTERN CLEAR", 124, 477, 11);
    word ("RUN", 98, whiteLamp, 9.6f);
    word ("BATTERY", 165, whiteLamp, 9.6f);
    word ("RUN / STOP", 122, 684, 11);

    frame (1506, 436, 1546, 458, 0.0f, ink, 1.2f);
    say ("S", 1526, 447, 11, Face::serif, ink);
    line ({ { 1519, 453 }, { 1533, 441 } }, ink, 1.0f);
    word ("BACK", tapAt, 477, 11);
    frame (1506, 557, 1546, 579, 0.0f, ink, 1.2f);
    say ("D.S.", 1526, 568, 11, Face::serif, ink);
    frame (1470, 673, 1582, 694, 0.0f, ink, 1.2f);
    word ("WRITE / NEXT", tapAt, 684, 11);
    word ("TAP", tapAt, 720, 11);
}

void Printer::keys() const
{
    word ("PITCH MODE", 286, 441, 13, paper);
    word ("FUNCTION", 266, whiteLamp, 12);
    word ("NORMAL", 327, 595, 10.6f);
    word ("MODE", 327, 609, 10.6f);
    tag ("BAR", 252, 684, 44, 21, 12);

    static constexpr const char* notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
    int white = 0;
    for (int i = 0; i < 13; ++i)
    {
        word (juce::String (notes[i]).replaceCharacter ('#', 0x266f), keyboard[(size_t) i], 440, 12, paper);
        if (isBlack (i))
            continue;
        const auto number = juce::String (++white);
        word (number, keyboard[(size_t) i], 684, 13, orange);
        tag (number, keyboard[(size_t) i], 720, 33, 19, 13);
    }
    word ("PATTERN", 338, 684, 11, orange);
    word ("SELECTOR", 337, 720, 13);
    for (const auto& [x, name] : { std::pair { 458.0f, "DEL" }, std::pair { 547.0f, "INS" } }) // they work with FUNCTION
    {
        word (name, x, 566, 11, paper);
        tag (name, x, 714, 38, 18, 11);
    }
    // Between the white keys.
    for (const float x : { 458.0f, 546.0f, 636.0f, 725.0f, 814.0f, 903.0f, 992.0f })
        path ({ { x, x == 636.0f || x == 992.0f ? 451.0f : 579.0f }, { x, 666 } });
}

void Printer::timing() const
{
    word ("TIME MODE", 1265, 442, 12.4f);
    for (const float x : { 1175.0f, 1264.0f, 1353.0f })
        path ({ { x, 474 }, { x, 512 } });
    for (const float x : { 1175.0f, 1264.0f, 1353.0f })
        path ({ { x, 547 }, { x, x == 1175.0f ? 706.0f : 666.0f } });
    word ("TRANSPOSE", 1175, 521, 10, paper);
    path ({ { 1103, 530 }, { 1253, 530 } }, paper);
    path ({ { 1175, 530 }, { 1175, 545 } }, paper);
    word ("DOWN", 1131, 538, 10, paper);
    word ("UP", 1219, 538, 10, paper);
    word ("ACCENT", 1309, 530, 11, paper);
    word ("SLIDE", 1392, 530, 11, paper);
    path ({ { 1353, 516 }, { 1353, 545 } }, paper);

    // A note, a note that goes on, a rest.
    const auto quaver = juce::String::charToString ((juce::juce_wchar) 0x266a);
    dot (at (1118, 491), 5.0f);
    note (quaver, 1143, 488, 24);
    g.setColour (ink);
    g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (at (1201, 491)), 1.3f);
    note (quaver, 1228, 488, 24);
    juce::Path tie;
    tie.startNewSubPath (at (1204, 507));
    tie.quadraticTo (at (1214, 513), at (1224, 506));
    g.strokePath (tie, juce::PathStrokeType (1.3f));
    path ({ { 1283, 491 }, { 1301, 491 } });
    dot (at (1315, 482), 2.4f);
    juce::Path rest;
    rest.startNewSubPath (at (1314, 484));
    rest.quadraticTo (at (1322, 487), at (1327, 479));
    rest.lineTo (at (1318, 505));
    g.setColour (ink);
    g.strokePath (rest, juce::PathStrokeType (1.7f));

    word ("STEP", 1131, 684, 11);
    note (quaver + quaver + quaver, 1219, 679, 15);
    path ({ { 1206, 692 }, { 1206, 699 }, { 1213, 699 } });
    word ("3", 1219, 699, 8.6f);
    path ({ { 1225, 699 }, { 1232, 699 }, { 1232, 692 } });
    word ("A", 1309, 675, 10, orange);
    word ("B", 1398, 675, 10, orange);
    path ({ { 1270, 684 }, { 1436, 684 } }, orange);
    path ({ { 1353, 669 }, { 1353, 683 } }, orange);
    word ("PATT. SECTION", 1351, 693, 10, orange);
    static constexpr const char* numbers[] = { "9", "0", "100", "200" };
    for (size_t i = 0; i < timeKeys.size(); ++i)
        tag (numbers[i], timeKeys[i], 720, i < 2 ? 33.0f : 40.0f, 19, 13);
}

// Scratches that go through the lettering too, always the same ones.
void scratches (juce::Graphics& g, juce::Rectangle<float> area, int count, juce::Colour colour, int seed)
{
    juce::Random dice (seed);
    for (int i = 0; i < count; ++i)
    {
        const juce::Point<float> from (area.getX() + dice.nextFloat() * area.getWidth(), area.getY() + dice.nextFloat() * area.getHeight());
        const float turn = 0.4f + 1.6f * (dice.nextFloat() - 0.5f), length = 8.0f + 46.0f * dice.nextFloat() * dice.nextFloat();
        const auto to = from + juce::Point<float> (std::cos (turn), std::sin (turn)) * length;
        const auto bow = (from + to) * 0.5f + juce::Point<float> (dice.nextFloat() - 0.5f, dice.nextFloat() - 0.5f) * 5.0f;
        juce::Path p;
        p.startNewSubPath (from);
        p.quadraticTo (bow, to);
        g.setColour (colour.withMultipliedAlpha (0.35f + 0.65f * dice.nextFloat()));
        g.strokePath (p, juce::PathStrokeType (0.5f + 0.5f * dice.nextFloat()));
    }
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const Printer p (g);
    p.top (side);
    p.middle (title, line);
    p.ends();
    p.keys();
    p.timing();
    scratches (g, picture.box (15, 24, 1640, 755), 120, juce::Colour (0x90c9c5ba), 1981);
    // Words that thumbs have half rubbed away.
    for (const auto& [x, y, w] : { std::tuple { 140.0f, 688.0f, 58.0f }, std::tuple { 1540.0f, 718.0f, 44.0f }, std::tuple { 1505.0f, 688.0f, 30.0f } })
    {
        const auto c = p.at (x, y);
        const juce::Graphics::ScopedSaveState keep (g);
        g.addTransform (juce::AffineTransform::scale (1.0f, 0.42f, c.x, c.y)); // a wide, flat patch that fades out all round
        juce::ColourGradient rub (juce::Colour (0xb0c4c0b6), c, juce::Colour (0x00c4c0b6), c.translated (w, 0.0f), true);
        g.setGradientFill (rub);
        g.fillEllipse (juce::Rectangle<float> (2.0f * w, 2.0f * w).withCentre (c));
    }
}

void stickers (juce::Graphics& g, const juce::Image& round, const juce::Image& wide, const juce::Image& torn, const juce::Image& black, const juce::Image& tall)
{
    const auto stick = [&g] (const juce::Image& image, juce::Point<float> centre, float width, float degrees, int seed)
    {
        if (image.isNull())
            return;
        const float scale = width / (float) image.getWidth(), high = (float) image.getHeight() * scale;
        const auto place = juce::AffineTransform::translation (-0.5f * (float) image.getWidth(), -0.5f * (float) image.getHeight()).scaled (scale).rotated (juce::degreesToRadians (degrees));
        juce::Graphics::ScopedSaveState saved (g);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        // Its shadow, then itself, faded by the light, then what the years did to it: only where it is.
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawImageTransformed (image, place.translated (centre.translated (1.2f, 1.6f)), true);
        g.setOpacity (1.0f);
        g.drawImageTransformed (image, place.translated (centre));
        g.reduceClipRegion (image, place.translated (centre));
        const auto area = juce::Rectangle<float> (width, high).withCentre (centre).expanded (6.0f);
        g.setColour (juce::Colour (0x1ec8b68a));
        g.fillRect (area);
        juce::ColourGradient shine (juce::Colour (0x30ffffff), area.getTopLeft(), juce::Colour (0x26000000), area.getBottomRight(), false);
        g.setGradientFill (shine);
        g.fillRect (area);
        scratches (g, area, 16, juce::Colour (0xa8e6e2d6), seed);
        scratches (g, area, 9, juce::Colour (0x70403a30), seed + 1);
    };
    stick (round, picture.at (92, 290), 98.0f, -13.0f, 88);
    stick (wide, picture.at (1050, 228), 142.0f, 4.0f, 91);
    stick (torn, picture.at (1572, 291), 92.0f, 17.0f, 95);
    stick (black, picture.at (367, 110), 72.0f, 9.0f, 97);
    stick (tall, picture.at (1337, 250), 55.0f, 4.0f, 99);
}
} // namespace omega::tb303::print
