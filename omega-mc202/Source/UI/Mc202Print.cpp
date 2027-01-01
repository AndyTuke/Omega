#include "UI/Mc202Print.h"

namespace omega::mc202::print
{
namespace
{
using namespace omega::ui;
constexpr float radians = juce::MathConstants<float>::pi / 180.0f;

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}

    void word (const juce::String& s, float px, float py, float capitals = 11.0f, int align = 0) const { say (s, px, py, capitals * 0.94f, Face::wide, ink, align); }
    void tag (const juce::String& s, float l, float r, float py) const // what a key does with SHIFT: dark on white
    {
        solid (l, py - 8.5f, r, py + 8.5f, 0.0f, ink);
        say (s, (l + r) * 0.5f, py, 10.5f, Face::medium, juce::Colour (0xff3a3b3e));
    }
    void sockets() const;
    void sliders() const;
    void knobs() const;
    void name (const juce::String& title, const juce::String& line) const;
    void keys() const;
    void note (float px, bool hollow, bool stem, int flags, int within) const;
    // Small signs, their middle there, in the panel's own pixels.
    void sign (float px, float py, std::initializer_list<juce::Point<float>> places, float thick = 1.2f) const
    {
        juce::Path p;
        bool first = true;
        for (const auto& q : places)
        {
            const auto there = map.at (px, py) + q;
            first ? p.startNewSubPath (there) : p.lineTo (there);
            first = false;
        }
        g.setColour (ink);
        g.strokePath (p, juce::PathStrokeType (thick));
    }
    void square (float px, float py) const { sign (px, py, { { -6, -3 }, { -6, 3 }, { -2, 3 }, { -2, -3 }, { 2, -3 }, { 2, 3 }, { 6, 3 }, { 6, -3 } }); }
    void envelope (float px, float py) const { sign (px, py, { { -11, 5 }, { -7, -5 }, { -4, -2 }, { 5, -2 }, { 11, 5 } }); }
};

void Printer::sockets() const
{
    for (const auto& [x, s] : { std::pair { 62.0f, "DC INPUT" }, std::pair { 198.0f, "IN" }, std::pair { 335.0f, "OUT" }, std::pair { 471.0f, "OUT" }, std::pair { 584.0f, "CAL" }, std::pair { 826.0f, "SAVE" }, std::pair { 880.0f, "LOAD" },
                                std::pair { 948.0f, "CV" }, std::pair { 1003.0f, "GATE" }, std::pair { 1070.0f, "CV" }, std::pair { 1125.0f, "GATE" }, std::pair { 1193.0f, "CV" }, std::pair { 1247.0f, "GATE" },
                                std::pair { 1334.0f, "PHONES" }, std::pair { 1425.0f, "OUTPUT" } })
        word (s, x, 14, 10.0f);
    // What they belong to, between two lines.
    const auto group = [this] (const char* s, float l, float r, float middle, float half, float py)
    {
        word (s, middle, py, 10.0f);
        line ({ { l, py }, { middle - half, py } }, ink, 1.1f);
        line ({ { middle + half, py }, { r, py } }, ink, 1.1f);
    };
    group ("SYNC", 198, 471, 335, 22, 36);
    group ("TAPE MEMORY", 784, 922, 853, 47, 36);
    group ("EXT KYBD IN", 926, 1025, 975.5f, 41, 36);
    group ("BUILT-IN SYNTH", 1034, 1161, 1097.5f, 50, 36);
    group ("EXT SYNTH", 1167, 1273, 1220, 39, 36);
    group ("OUT", 1040, 1273, 1160, 18, 56);
}

void Printer::sliders() const
{
    constexpr float head = 97, rule = 115, label = 143;
    line ({ { 2, rule }, { 1490, rule } }, ink, 1.6f);
    for (const float x : { 171.0f, 465.0f, 756.0f, 1102.0f, 1184.0f })
        line ({ { x, 80 }, { x, 378 } }, ink, 1.6f);
    for (const auto& [x, s] : { std::pair { 107.0f, "LFO" }, std::pair { 319.0f, "VCO" }, std::pair { 610.0f, "SOURCE MIXER" }, std::pair { 923.0f, "VCF" }, std::pair { 1142.0f, "VCA" }, std::pair { 1324.0f, "ENV" } })
        word (s, x, head, 18.0f);
    for (const auto& [x, s] : { std::pair { 62.0f, "RATE" }, std::pair { 126.0f, "DELAY" }, std::pair { 219.0f, "MOD" }, std::pair { 278.0f, "RANGE" }, std::pair { 379.0f, "PULSE WIDTH" }, std::pair { 667.0f, "SUB OSC" },
                                std::pair { 804.0f, "FREQ" }, std::pair { 867.0f, "RES" }, std::pair { 931.0f, "ENV" }, std::pair { 994.0f, "MOD" }, std::pair { 1057.0f, "KYBD" },
                                std::pair { 1230.0f, "A" }, std::pair { 1293.0f, "D" }, std::pair { 1357.0f, "S" }, std::pair { 1420.0f, "R" } })
        word (s, x, label);
    square (514, label);
    sign (578, label, { { -5, 3.5f }, { 5, -3.5f }, { 5, 3.5f } });

    // Eleven fine lines behind every row of sliders, between the troughs.
    const auto lines = [this] (std::initializer_list<std::pair<float, float>> gaps)
    {
        for (int i = 0; i <= 10; ++i)
            for (const auto& [l, r] : gaps)
            {
                const float y = map.y (sliderRow) + 45.0f - 9.0f * (float) i;
                g.setColour (ink.withAlpha (0.92f));
                g.fillRect (juce::Rectangle<float>::leftTopRightBottom (map.x (l), y - 0.5f, map.x (r), y + (i % 10 == 0 ? 0.9f : 0.5f)));
            }
    };
    lines ({ { 18.0f, 39.0f }, { 85.0f, 103.0f }, { 149.0f, 166.0f } });
    lines ({ { 177.0f, 196.0f }, { 242.0f, 260.0f }, { 308.0f, 328.0f }, { 374.0f, 392.0f } });
    lines ({ { 471.0f, 491.0f }, { 537.0f, 555.0f }, { 601.0f, 617.0f }, { 663.0f, 681.0f } });
    lines ({ { 762.0f, 781.0f }, { 827.0f, 844.0f }, { 890.0f, 908.0f }, { 954.0f, 971.0f }, { 1017.0f, 1034.0f }, { 1080.0f, 1097.0f } });
    lines ({ { 1190.0f, 1207.0f }, { 1253.0f, 1270.0f }, { 1316.0f, 1334.0f }, { 1380.0f, 1397.0f }, { 1443.0f, 1466.0f } });

    // The slide switches' places.
    for (int i = 0; i < 4; ++i)
        word (juce::StringArray { "16'", "8'", "4'", "2'" }[i], 300, 253.0f + 27.3f - 18.2f * (float) i, 9.0f);
    word ("LFO", 441, 215, 9.5f);
    sign (441, 232, { { -7, 0 }, { -3.5f, -3 }, { 0, 0 }, { 3.5f, 3 }, { 7, 0 } });
    word ("MAN", 441, 253, 9.5f);
    envelope (441, 274);
    word ("ENV", 441, 292, 9.5f);
    for (const auto& [y, s] : { std::pair { 197.0f, "1 OCT" }, std::pair { 242.0f, "2 OCT" }, std::pair { 287.0f, "2 OCT" } })
    {
        word (s, 733, y, 9.0f);
        word ("DOWN", 733, y + 13.0f, 9.0f);
    }
    for (const float y : { 225.0f, 270.0f })
        square (733, y);
    sign (733, 315, { { -6, -3 }, { -6, 3 }, { -3, 3 }, { -3, -3 }, { 3.5f, -3 }, { 3.5f, 3 }, { 6, 3 } });
    envelope (1143, 191);
    word ("ENV", 1143, 209, 9.5f);
    sign (1143, 299, { { -6, 3.5f }, { -3, 3.5f }, { -3, -3.5f }, { 3, -3.5f }, { 3, 3.5f }, { 6, 3.5f } });
    word ("GATE", 1143, 316, 9.5f);
}

void Printer::knobs() const
{
    for (const auto& [x, s] : { std::pair { 61.0f, "POWER" }, std::pair { 186.0f, "TUNE" }, std::pair { 333.0f, "PORTAMENTO" }, std::pair { 500.0f, "TEMPO" }, std::pair { 1174.0f, "ACCENT" }, std::pair { 1359.0f, "VOLUME" } })
        word (s, x, 402);
    const auto around = [this] (float px, float inner, float outer)
    {
        for (int i = -5; i <= 5; ++i)
        {
            const float a = radians * 30.0f * (float) i;
            const juce::Point<float> out (std::sin (a), -std::cos (a));
            g.setColour (ink);
            g.drawLine ({ map.at (px, knobRow) + out * inner, map.at (px, knobRow) + out * outer }, 1.3f);
        }
    };
    around (333, 26, 33);
    for (const float x : { 500.0f, 1174.0f, 1359.0f })
        around (x, 40, 48);
    for (const auto& [x, half, l, r] : { std::tuple { 333.0f, 39.0f, "SHORT", "LONG" }, std::tuple { 500.0f, 50.0f, "SLOW", "FAST" }, std::tuple { 1174.0f, 45.0f, "MIN", "MAX" }, std::tuple { 1359.0f, 45.0f, "MIN", "MAX" } })
    {
        const float y = half == 39.0f ? 540.0f : 553.0f;
        word (l, x - half, y, 9.0f);
        word (r, x + half, y, 9.0f);
    }
    // TUNE: two arrows round it, to flat and to sharp.
    const auto c = map.at (186, knobRow);
    for (const float way : { -1.0f, 1.0f })
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, 29.0f, 29.0f, 0.0f, way * 62.0f * radians, way * 142.0f * radians, true);
        g.setColour (ink);
        g.strokePath (arc, juce::PathStrokeType (1.3f));
        const float a = way * 142.0f * radians;
        const auto tip = c + juce::Point<float> (std::sin (a), -std::cos (a)) * 29.0f;
        const juce::Point<float> on (way * std::cos (a), way * std::sin (a)), side (-on.y, on.x);
        juce::Path head;
        head.addTriangle (tip + on * 5.0f, tip + side * 3.2f, tip - side * 3.2f);
        g.fillPath (head);
    }
    say (juce::String::charToString ((juce::juce_wchar) 0x266d), 152, 535, 15.0f, Face::serifUpright, ink);
    say (juce::String::charToString ((juce::juce_wchar) 0x266f), 220, 535, 15.0f, Face::serifUpright, ink);

    // The mains switch: part of the front, as the computer's own is the one that counts.
    const auto button = juce::Rectangle<float> (37.0f, 50.0f).withCentre (map.at (61, 482));
    g.setColour (juce::Colour (0xff070708));
    g.fillRoundedRectangle (button, 2.5f);
    g.setGradientFill ({ juce::Colour (0xff3b3b3f), button.getX(), button.getY(), juce::Colour (0xff121214), button.getX(), button.getBottom(), false });
    g.fillRoundedRectangle (button.reduced (2.5f), 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.20f));
    g.drawLine (button.getX() + 4.0f, button.getY() + 4.0f, button.getRight() - 4.0f, button.getY() + 4.0f, 1.0f);
    word ("ON", 104, 466, 9.0f, 1);
    word ("OFF", 104, 500, 9.0f, 1);
    sign (95, 466, { { -4, 2.5f }, { 4, 2.5f } }, 1.8f);
    sign (95, 500, { { -4, 2.5f }, { -2.5f, 2.5f }, { -2.5f, -2.5f }, { 2.5f, -2.5f }, { 2.5f, 2.5f }, { 4, 2.5f } }, 1.4f);
}

void Printer::name (const juce::String& title, const juce::String& line) const
{
    mark (769, 402);
    // The name is printed in a screen of dots.
    {
        const auto area = map.box (722, 446, 994, 499);
        juce::RectangleList<float> dots;
        for (float y = area.getY(); y < area.getBottom(); y += 2.9f)
            for (float x = area.getX(); x < area.getRight(); x += 2.9f)
                dots.addWithoutMerging ({ x, y, 2.15f, 2.15f });
        juce::Path screen;
        for (const auto& d : dots)
            screen.addRectangle (d);
        const juce::Graphics::ScopedSaveState keep (g);
        g.reduceClipRegion (screen);
        squared (title, 722, 446, 722.0f + juce::jmin (272.0f, 45.3f * (float) title.length()), 499, ink);
    }
    say (line, 722, 522, 24.0f, Face::wide, ink, 1);

    static constexpr const char* left[] = { "PLAY", "PITCH", "STEP", "GATE" }, *right[] = { "CYCLE", "BATT", "PORTA", "ACC" };
    for (int i = 0; i < 4; ++i)
    {
        const float y = 601.0f + 16.0f * (float) i;
        word (left[i], 707, y, 9.0f, 1);
        word (right[i], 978, y, 9.0f, 1);
    }
}

// A note's sign under a key: its head, its stem with flags, and how many go in the time of two.
void Printer::note (float px, bool hollow, bool stem, int flags, int within) const
{
    const auto at = map.at (px, within > 0 ? 874.0f : 877.0f);
    const auto turn = juce::AffineTransform::rotation (stem ? -0.35f : 0.0f, at.x, at.y);
    juce::Path head;
    head.addEllipse (juce::Rectangle<float> (stem ? 6.0f : 9.0f, stem ? 4.4f : 6.2f).withCentre (at));
    g.setColour (ink);
    hollow ? g.strokePath (head, juce::PathStrokeType (1.4f), turn) : g.fillPath (head, turn);
    const auto foot = at + juce::Point<float> (2.7f, -0.8f), top = foot.translated (0.0f, -12.5f);
    if (stem)
        g.drawLine ({ foot, top }, 1.1f);
    for (int i = 0; i < flags; ++i)
    {
        juce::Path flag;
        const auto from = top.translated (0.0f, 3.4f * (float) i);
        flag.startNewSubPath (from);
        flag.quadraticTo (from.translated (1.0f, 3.6f), from.translated (4.6f, 6.4f));
        g.strokePath (flag, juce::PathStrokeType (1.3f));
    }
    if (within > 0)
    {
        juce::Path bow;
        bow.startNewSubPath (at.translated (-5.0f, 4.0f));
        bow.quadraticTo (at.translated (0.0f, 7.5f), at.translated (5.0f, 4.0f));
        g.strokePath (bow, juce::PathStrokeType (1.0f));
        word (juce::String (within), px, 889, 8.0f);
    }
}

void Printer::keys() const
{
    line ({ { 4, 565 }, { 690, 565 } }, ink, 1.6f);
    line ({ { 1028, 565 }, { 1488, 565 } }, ink, 1.6f);
    for (const float x : { 126.0f, 399.0f, 511.0f, 1128.0f })
        line ({ { x, 571 }, { x, 672 } }, ink, 1.1f);

    constexpr float over = 586;
    tag ("TAP", 153, 209, over);
    tag ("REAL TIME", 222, 302, over);
    tag ("TAPE SYNC", 306, 387, over);
    tag ("CYCLE", 1043, 1103, over);
    tag ("DEL", 1152, 1212, over);
    tag ("INS", 1236, 1294, over);
    tag ("DEL", 1318, 1376, over);
    tag ("COPY", 1400, 1458, over);
    const auto bracket = [this] (const char* s, float l, float r, float half)
    {
        constexpr float y = 664, top = 649;
        const float middle = (l + r) * 0.5f;
        line ({ { l, top }, { l, y }, { middle - half, y } }, ink, 1.1f);
        line ({ { middle + half, y }, { r, y }, { r, top } }, ink, 1.1f);
        word (s, middle, y);
    };
    bracket ("TRANSPOSE", 181, 345, 42);
    bracket ("STEP", 1182, 1265, 21);
    bracket ("MEAS", 1347, 1429, 23);

    // Over the little keyboard: gates, and what its black keys do with SHIFT.
    constexpr float names = 700;
    for (const auto& [x, s] : { std::pair { 193.0f, "0 REST" }, std::pair { 256.0f, "1 STACC" }, std::pair { 324.0f, "2 NON LEG" }, std::pair { 431.0f, "3 LEGATO" }, std::pair { 495.0f, "4 TIE" } })
        word (s, x, names, 10.0f);
    tag ("POWER SAVE", 556, 641, names);
    solid (648, names - 8.5f, 812, names + 8.5f, 0.0f, ink);
    const juce::Colour dark (0xff3a3b3e);
    say ("STEP", 671, names, 10.5f, Face::medium, dark);
    say ("MEMORY  CHECK", 756, names, 10.5f, Face::medium, dark);
    tag ("ACCENT", 817, 874, names);
    tag (juce::String::charToString ((juce::juce_wchar) 0x266f) + " / " + juce::String::charToString ((juce::juce_wchar) 0x266d), 885, 933, names);
    solid (999, names - 8.5f, 1170, names + 8.5f, 0.0f, ink);
    say ("SAVE", 1023, names, 10.5f, Face::medium, dark);
    say ("VERIFY", 1086, names, 10.5f, Face::medium, dark);
    say ("LOAD", 1146, names, 10.5f, Face::medium, dark);

    note (whiteKey (0), true, false, 0, 0);
    note (whiteKey (1), true, true, 0, 0);
    for (int i = 2; i < 6; ++i)
        note (whiteKey (i), false, true, i - 2, 0);
    note (whiteKey (6), false, true, 0, 3);
    note (whiteKey (7), false, true, 1, 3);
    note (whiteKey (8), false, true, 2, 6);
    for (int i = 0; i < 10; ++i)
        word (juce::String ((i + 1) % 10), whiteKey (9 + i), 869, 12.0f);

    dot (map.at (1339, 755), 3.0f);
    word ("PORTA", 1341, 866, 11.5f);
    word ("ACC", 1434, 866, 11.5f);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line)
{
    const Printer p (g);
    p.sockets();
    p.sliders();
    p.knobs();
    p.name (title, line);
    p.keys();
}
} // namespace omega::mc202::print
