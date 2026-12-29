#include "UI/GrindPrint.h"

#include <UI/PanelArt.h>

#include <cmath>
#include <initializer_list>
#include <map>
#include <vector>

namespace omega::grind
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xfff3f3f1), orange (0xffff5a30), black (0xff1b1b1c);
constexpr float title = 14.5f, name = 12.0f, socketName = 10.6f, small = 10.5f;

// One of the oscillator's symbols, in a square 20 wide. Lines are drawn, closed shapes filled.
struct Symbol { std::vector<std::vector<juce::Point<float>>> lines, shapes; std::vector<juce::Rectangle<float>> dots, rings; };
using Points = std::vector<juce::Point<float>>;
Points wave (float from, float to, float y, float high, float cycles, int count = 24)
{
    Points p;
    for (int i = 0; i <= count; ++i)
    {
        const float t = (float) i / (float) count;
        p.push_back ({ from + t * (to - from), y - high * std::sin (juce::MathConstants<float>::twoPi * cycles * t) });
    }
    return p;
}
juce::Rectangle<float> round (float x, float y, float r) { return { x - r, y - r, 2.0f * r, 2.0f * r }; }

const std::vector<Symbol>& symbols()
{
    static const std::vector<Symbol> all = []
    {
        std::vector<Symbol> s (20);
        s[0].lines = { { { 3, 8 }, { 9, 4 }, { 9, 8 }, { 17, 3 } }, { { 3, 17 }, { 3, 12 }, { 9, 12 }, { 9, 17 }, { 17, 17 }, { 17, 11 } } };  // saw and square
        s[1].lines = { wave (3, 17, 10, 5.5f, 1) };                                                                                            // a bent sine
        s[2].lines = { { { 9, 7 }, { 13, 7 }, { 13, 12 } }, { { 7, 10 }, { 7, 14 }, { 10, 14 } } };                                            // two operators
        s[2].shapes = { { { 3, 3 }, { 9, 3 }, { 9, 9 }, { 3, 9 } }, { { 10, 11 }, { 17, 11 }, { 17, 17 }, { 10, 17 } } };
        s[3].lines = { { { 10, 18 }, { 10, 4 } } };                                                                                            // an ear of grain
        for (const float y : { 5.0f, 9.0f, 13.0f })
            for (const float side : { -1.0f, 1.0f })
                s[3].shapes.push_back ({ { 10, y + 3 }, { 10 + side * 5, y }, { 10 + side * 4, y + 3.5f } });
        for (const float y : { 6.0f, 10.0f, 14.0f })                                                                                           // harmonics
            s[4].lines.push_back ({ { 3, y + 1.5f }, { 6.5f, y - 1.5f }, { 10, y + 1.5f }, { 13.5f, y - 1.5f }, { 17, y + 1.5f } });
        s[5].lines = { { { 12, 3 }, { 12, 15 } } };                                                                                            // stacked notes
        s[5].rings = { round (9.4f, 15, 2.4f), round (9.4f, 10.5f, 2.4f), round (9.4f, 6, 2.4f) };
        s[6].dots = { { 3, 4, 14, 9 } };                                                                                                       // a speech bubble
        s[6].shapes = { { { 6, 11 }, { 5, 17 }, { 11, 12 } } };
        s[7].lines = { wave (3, 17, 10, 4.5f, 1), wave (3, 17, 10, -4.5f, 1), { { 2, 10 }, { 18, 10 } } };                                    // a string
        s[8].lines = { { { 3, 9 }, { 3, 4 }, { 8, 10 }, { 8, 6 }, { 13, 13 }, { 13, 9 }, { 17, 16 } } };                                       // saws
        for (int x = 0; x < 3; ++x)                                                                                                            // a table of waves
            for (int y = 0; y < 3; ++y)
                s[9].shapes.push_back ({ { 3.0f + 5.0f * (float) x, 4.0f + 4.5f * (float) y }, { 7.0f + 5.0f * (float) x, 4.0f + 4.5f * (float) y },
                                         { 7.0f + 5.0f * (float) x, 7.0f + 4.5f * (float) y }, { 3.0f + 5.0f * (float) x, 7.0f + 4.5f * (float) y } });
        for (const auto& [x, y] : std::initializer_list<juce::Point<float>> { { 6, 5 }, { 13, 4 }, { 10, 10 }, { 5, 13 }, { 14.5f, 13 } }) // rain
        {
            s[10].shapes.push_back ({ { x, y - 2.5f }, { x + 1.9f, y + 1.5f }, { x - 1.9f, y + 1.5f } });
            s[10].dots.push_back (round (x, y + 1.7f, 1.9f));
        }
        s[11].lines = { { { 2, 10 }, { 4, 7 }, { 5.5f, 13 }, { 7, 4 }, { 8.5f, 16 }, { 10, 3 }, { 11.5f, 15 }, { 13, 6 }, { 14.5f, 13 }, { 16, 8 }, { 18, 10 } } }; // noise
        for (const auto& [x, y] : std::initializer_list<juce::Point<float>> { { 5, 4 }, { 10, 6 }, { 15, 4 }, { 4, 10 }, { 8.5f, 11 }, { 13, 10 }, { 17, 11 }, { 6, 16 }, { 11, 15.5f }, { 15.5f, 16 } }) // dust
            s[12].dots.push_back (round (x, y, 1.2f));
        for (const float y : { 4.0f, 7.0f, 10.0f, 13.0f, 16.0f })                                                                              // strings
            s[13].lines.push_back ({ { 3, y }, { 17, y } });
        s[14].lines = { { { 3, 14 }, { 4, 5 }, { 5, 14 }, { 6, 5 }, { 7.3f, 14 }, { 8.6f, 6 }, { 10, 13 }, { 11.6f, 7 }, { 13.4f, 12.5f }, { 15.4f, 8 }, { 17.5f, 11 } } }; // a falling wave
        s[15].rings = { round (10, 9.5f, 6.8f) };                                                                                              // a bass drum on its feet
        s[15].dots = { round (10, 13, 1.8f) };
        s[15].lines = { { { 4.5f, 14 }, { 3, 18 } }, { { 15.5f, 14 }, { 17, 18 } } };
        s[16].rings = { { 3.5f, 3, 13, 5 } };                                                                                                  // a snare drum
        s[16].lines = { { { 3.5f, 5.5f }, { 3.5f, 14 }, { 7, 16.5f }, { 13, 16.5f }, { 16.5f, 14 }, { 16.5f, 5.5f } }, { { 6.5f, 9 }, { 6.5f, 15 } }, { { 10, 9.5f }, { 10, 16 } }, { { 13.5f, 9 }, { 13.5f, 15 } } };
        s[17].shapes = { { { 2, 10 }, { 8, 8.6f }, { 10, 5 }, { 12, 8.6f }, { 18, 10 }, { 12, 11.4f }, { 10, 15 }, { 8, 11.4f } } };           // a pair of hats
        s[18].shapes = { { { 7, 6 }, { 13, 6 }, { 15.5f, 17 }, { 4.5f, 17 } } };                                                               // a cowbell
        s[18].lines = { { { 8, 6 }, { 8, 3 }, { 12, 3 }, { 12, 6 } } };
        for (const float x : { 6.0f, 14.0f })                                                                                                  // a pair of toms
        {
            s[19].rings.push_back ({ x - 3.6f, 5.5f, 7.2f, 3.6f });
            s[19].lines.push_back ({ { x - 3.6f, 7.5f }, { x - 3.6f, 13 }, { x, 14.8f }, { x + 3.6f, 13 }, { x + 3.6f, 7.5f } });
        }
        return s;
    }();
    return all;
}

void printSymbol (juce::Graphics& g, juce::Point<float> centre, int which)
{
    constexpr float size = 17.4f;
    const bool filled = which >= 10; // bank B's are black on white
    const auto box = juce::Rectangle<float> (size, size).withCentre (centre);
    g.setColour (ink);
    if (filled)
        g.fillRoundedRectangle (box, 2.4f);
    else
        g.drawRoundedRectangle (box.reduced (0.5f), 2.4f, 1.0f);
    g.setColour (filled ? black : ink);
    const float scale = size * 0.9f / 20.0f;
    const auto put = juce::AffineTransform::translation (-10.0f, -10.0f).scaled (scale).translated (centre);
    const auto& s = symbols()[(size_t) which];
    const auto pathOf = [&put] (const Points& points, bool closed)
    {
        juce::Path p;
        p.startNewSubPath (points.front());
        for (const auto& q : points)
            p.lineTo (q);
        if (closed)
            p.closeSubPath();
        p.applyTransform (put);
        return p;
    };
    for (const auto& line : s.lines)
        g.strokePath (pathOf (line, false), juce::PathStrokeType (1.15f, juce::PathStrokeType::curved));
    for (const auto& shape : s.shapes)
        g.fillPath (pathOf (shape, true));
    for (const auto& d : s.dots)
        g.fillEllipse (d.transformedBy (put));
    for (const auto& r : s.rings)
        g.drawEllipse (r.transformedBy (put), 1.1f);
}

// The name, in letters made of two lines side by side. Any name can be set, but only these letters have the shape.
void printName (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& text)
{
    static const std::map<juce::juce_wchar, std::vector<Points>> letters {
        { 'G', { { { 9, 1 }, { 1, 1 }, { 1, 9 }, { 9, 9 }, { 9, 5 }, { 5, 5 } } } }, { 'R', { { { 1, 9 }, { 1, 1 }, { 9, 1 }, { 9, 5 }, { 3, 5 }, { 9, 9 } } } },
        { 'I', { { { 5, 1 }, { 5, 9 } } } }, { 'N', { { { 1, 9 }, { 1, 1 }, { 9, 9 }, { 9, 1 } } } }, { 'D', { { { 1, 1 }, { 9, 1 }, { 9, 9 }, { 1, 9 } } } } };
    float wide = 0.0f;
    for (const auto c : text)
        wide += c == 'I' ? 5.0f : 12.0f;
    juce::Path all;
    float x = 0.0f;
    bool drawn = true;
    for (const auto c : text)
    {
        const auto found = letters.find (c);
        if (found == letters.end())
        {
            drawn = false;
            break;
        }
        for (const auto& line : found->second)
        {
            all.startNewSubPath (line.front().translated (c == 'I' ? x - 3.5f : x, 0.0f));
            for (const auto& q : line)
                all.lineTo (q.translated (c == 'I' ? x - 3.5f : x, 0.0f));
        }
        x += c == 'I' ? 5.0f : 12.0f;
    }
    g.setColour (orange);
    if (! drawn) // another name than the one the letters were made for
    {
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", area.getHeight() * 1.1f, juce::Font::bold)));
        g.drawFittedText (text, area.toNearestInt(), juce::Justification::centred, 1, 0.5f);
        return;
    }
    all = all.createPathWithRoundedCorners (1.6f);
    all.applyTransform (juce::AffineTransform::scale (area.getWidth() / (wide - 2.0f), area.getHeight() / 10.0f).translated (area.getTopLeft()));
    const auto joints = juce::PathStrokeType::curved;
    g.strokePath (all, juce::PathStrokeType (5.4f, joints));
    g.setColour (black);
    g.strokePath (all, juce::PathStrokeType (2.0f, joints));
}
} // namespace

void printPanel (juce::Graphics& g, const juce::String& titleText)
{
    const PanelPrinter p (g, picture, ink);
    const auto say = [&p] (const char* text, float x, float y, float capitals = name, int align = 0, juce::Colour c = ink) { p.say (text, x, y, capitals, Face::narrowBold, c, align); };

    // The sockets' names: framed for what goes in, on dark plates for what comes out.
    static constexpr const char* names[2][17] = {
        { "OSC TIMBRE", "OSC HAR", "OSC FM", "OSC MORPH", "VCF IN", "VCF CUTOFF", "VCF RES", "MIX 1", "MIX 2", "VC MIX", "VC MIX", "LFO TRI", "OSC OUT 1", "OSC OUT 2", "ENV", "VCA / LINE", "PHONES" },
        { "OSC MODEL", "OSC V/OCT", "OSC LEVEL", "OSC TRIG", "TEMPO", "PLAY/STOP", "RESET", "HOLD", "ENV GATE", "VCA CV", "LFO RATE", "LFO SQU", "NOISE", "ASSIGN", "KB CV", "GATE", "VCF" } };
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i < 17; ++i)
        {
            const float x = place::socketX + place::socketStep * (float) i, y = place::socketY[row] - 42.0f;
            if (i < (row == 0 ? 10 : 11))
                p.frame (x - 41, y - 10.5f, x + 41, y + 10.5f, 3.0f, ink, 1.3f);
            else
                p.solid (x - 41, y - 10.5f, x + 41, y + 10.5f, 3.0f, black);
            say (names[row][i], x, y, socketName);
        }
    p.frame (1887, 148, 1933, 170, 3.0f, ink, 1.3f);
    say ("IN", 1910, 159);
    p.solid (1887, 171, 1933, 193, 3.0f, black);
    say ("OUT", 1910, 182);
    say ("MIDI IN", 190, 99);
    say ("MIDI OUT/THRU", 322, 99);

    for (const float x : { 190.0f, 322.0f })
        art::midiSocket (g, picture.at (x, 184));

    // The sections: an orange band with the name, and a line round what belongs to it.
    struct Section { const char* text; float l, t, r, b; };
    for (const auto& s : { Section { "OSCILLATOR", 76, 271, 997, 535 }, { "FILTER (VCF)", 1003, 271, 1693, 535 }, { "OUTPUT (VCA)", 1696, 271, 1925, 535 },
                           { "ENVELOPE", 76, 535, 765, 718 }, { "VIBRATO", 768, 535, 997, 718 }, { "MODULATION", 1003, 535, 1463, 718 }, { "UTILITY", 1466, 535, 1925, 718 },
                           { "SEQUENCER", 76, 725, 1925, 968 } })
    {
        p.line ({ { s.l + 1, s.t + 6 }, { s.l + 1, s.b }, { s.r - 1, s.b }, { s.r - 1, s.t + 6 } }, orange, 1.5f);
        p.say (s.text, s.l + 14, s.t + 12, title, Face::narrow, ink, 1);
    }

    // The big knobs' names and marks.
    const auto bigKnob = [&] (const char* text, float x, float y)
    {
        say (text, x, y - 70);
        p.marks (picture.at (x, y), -150, 150, 11, 33.5f, 39.5f, 1.5f);
        const auto c = picture.at (x, y);
        g.setColour (ink);
        g.drawLine (c.x, c.y - 33.5f, c.x, c.y - 40.0f, 1.5f);
    };
    static constexpr const char *top[8] = { "TIMBRE", "HARMONICS", "FREQUENCY", "MORPH", "CUTOFF", "RESONANCE", "VCF MOD", "VOLUME" },
                                *low[8] = { "ATTACK", "DECAY", "SUSTAIN", "OSC MOD", "LFO RATE", nullptr, "GLIDE", "VC MIX" };
    for (int i = 0; i < 8; ++i)
    {
        bigKnob (top[i], place::columns[i], place::topRow);
        if (low[i] != nullptr)
            bigKnob (low[i], place::columns[i], place::lowRow);
    }
    bigKnob ("TEMPO/GATE LENGTH", 190, 853);

    // The small ones, with their signs and what they belong to.
    for (const auto& [x, y] : { std::pair { 535.0f, place::topRow }, { 190.0f, place::smallRow }, { 880.0f, place::smallRow } })
    {
        say ("-", x - 17, y + 28, 13.0f);
        say ("+", x + 17, y + 28, 13.0f);
    }
    say ("FM", 535, 347);
    for (const float x : { 190.0f, 880.0f })
        p.line ({ { x, 437 }, { x, 463 } }, ink, 1.5f);

    // The models: a symbol over and under each lamp.
    say ("A", 403, 467, 13.0f);
    say ("B", 403, 515, 13.0f);
    for (int i = 0; i < 20; ++i)
        printSymbol (g, picture.at (place::modelLampX + place::modelLampStep * (float) (i % 10), i < 10 ? 467.0f : 515.0f), i);
    say ("BANK", 305, 435);
    say ("MODEL", 766, 435);

    // The switches.
    const auto switched = [&] (const char* text, const char* left, const char* right, float x, float y)
    {
        say (text, x, y - 48);
        if (left != nullptr)
        {
            say (left, x - 29, y, small + 0.8f, -1);
            say (right, x + 29, y, small + 0.8f, 1);
        }
    };
    switched ("MODE", "LO", "HI", place::columns[4], place::switchRow);
    switched ("MOD SOURCE", "ENV", "LFO", place::columns[5], place::switchRow);
    switched ("MOD POLARITY", "POS", "NEG", place::columns[6], place::switchRow);
    switched ("VCA MODE", "ENV", "ON", place::columns[7], place::switchRow);
    say ("LPG", place::columns[7], place::switchRow - 30, small + 0.8f);
    say ("SHAPE", place::columns[5], place::shapeRow - 33);
    const float y = place::shapeRow, x = place::columns[5];
    p.line ({ { x - 49, y + 7 }, { x - 43, y + 7 }, { x - 43, y - 7 }, { x - 35, y - 7 }, { x - 35, y + 7 }, { x - 29, y + 7 } }, ink, 1.4f);
    p.line ({ { x + 29, y + 7 }, { x + 36, y - 7 }, { x + 43, y + 7 } }, ink, 1.4f);
    say ("LO/MIX 1", 1757, 707, small);
    say ("HI/MIX 2", 1862, 707, small);

    // The sequencer. White boxes are for what SHIFT does.
    const auto boxed = [&] (const char* text, float cx, float cy)
    {
        const float half = p.lineOf (text, small, Face::narrowBold).getBoundingBox (0, -1, true).getWidth() * 0.5f / picture.scaleX + 5.0f;
        p.solid (cx - half, cy - 8.5f, cx + half, cy + 8.5f, 3.0f);
        say (text, cx, cy, small, 0, black);
    };
    boxed ("SWING", 190, 926);
    say ("HOLD/", 377, 840, small);
    say ("REST", 377, 856, small);
    say ("RESET/", 464, 840, small);
    say ("ACCENT", 464, 856, small);
    say ("ARP", 551, 839, small);
    boxed ("SET END", 551, 857);
    say ("PATTERN", 639, 839, small);
    boxed ("BANK", 639, 857);
    boxed ("SHIFT", 377, 936);
    say ("PAGE", 464, 936, small);
    say ("PLAY/STOP", 551, 936, small);
    say ("REC", 639, 936, small);
    say ("OCTAVE/LOCATION", 865, 776, small);
    for (int i = 0; i < 8; ++i)
    {
        const auto digit = juce::String (i + 1);
        p.say (digit, place::locationX + place::locationStep * (float) i, 840, small, Face::narrowBold);
        p.say (digit, place::lowerX + place::socketStep * (float) i, 959, small, Face::narrowBold);
    }
    boxed ("KYBD", 821, 936);
    boxed ("STEP", 908, 936);
    for (const float side : { -1.0f, 1.0f })
    {
        juce::Path arrow;
        const auto c = picture.at (865 + side * 110, place::keyRowLow);
        arrow.addTriangle (c.x + side * 9.5f, c.y, c.x - side * 9.5f, c.y - 9.0f, c.x - side * 9.5f, c.y + 9.0f);
        g.setColour (ink);
        g.fillPath (arrow);
    }
    printName (g, picture.box (1637, 784, 1794, 828), titleText);
    say ("POWER", 1832, 776, small);
    p.mark (1832, 895);

    // Ours, on the case's edge: how it follows the song, and what two of the sockets carry.
    say ("TEMPO TAKES", place::tempoX - 62, place::songY, small, -1);
    say ("ASSIGN CARRIES", place::assignX - 62, place::songY, small, -1);
    say ("SONG SYNC", place::syncX - 65, place::songY, small, -1);
    say ("OFF", place::syncX - 32, place::songY, small, -1);
    say ("ON", place::syncX + 32, place::songY, small, 1);
    say ("STEPS PER BEAT", place::stepsX - 80, place::songY, small, -1);
    say ("1", place::stepsX - 53, place::songY, small, -1);
    say ("8", place::stepsX + 53, place::songY, small, 1);
    PanelPrinter::slot (g, picture.at (place::syncX, place::songY), place::slidePitch + 25.0f, 17.0f, true);
    PanelPrinter::slot (g, picture.at (place::stepsX, place::songY), 3.0f * place::slidePitch + 25.0f, 17.0f, true);
}
} // namespace omega::grind
