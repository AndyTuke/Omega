#include "UI/Sp12Print.h"

#include <utility>

namespace omega::sp12::print
{
namespace
{
using namespace omega::ui;

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}
    void word (const juce::String& s, float px, float py, float capitals = 6.6f, int align = 0) const { say (s, px, py, capitals, Face::wide, ink, align); }
    void pair (const char* upper, const char* lower, float px, float py) const
    {
        word (upper, px, py - 5.2f);
        word (lower, px, py + 5.2f);
    }
    // A numbered list, a line between each two.
    void list (std::initializer_list<const char*> items, float px, float py, float width, float apart) const
    {
        int i = 0;
        for (const char* s : items)
        {
            const float y = py + apart * (float) i;
            if (i++ > 0)
                line ({ { px - 4, y - 0.5f * apart }, { px + width, y - 0.5f * apart } }, ink.withAlpha (0.75f), 0.8f);
            word (s, px, y, 6.0f, 1);
        }
    }
    void headings() const;
    void modules() const;
    void programming() const;
    void performance() const;
    void master() const;
    void name (const juce::String& title, const juce::String& under) const;
};

void Printer::headings() const
{
    const juce::Colour dark { 0xff101218 };
    for (const auto& [s, x, y] : { std::tuple { "Set-up", 26.0f, 46.0f }, { "Cassette/Disk", 317.0f, 46.0f }, { "Sync", 630.0f, 46.0f }, { "Sample", 776.0f, 46.0f }, { "Master Control", 1088.0f, 46.0f },
                                   { "Programming", 26.0f, 256.0f }, { "Performance", 26.0f, 371.0f } })
        say (s, x, y + 10.0f, 11.0f, Face::humanist, dark, 1);
}

void Printer::modules() const
{
    list ({ "11  MULTI PITCH", "12  MULTI LEVEL", "13  EXIT MULTI MODE", "14  DYNAMIC BUTTONS", "15  DEFINE MIX", "16  SELECT MIX", "17  CHANNEL ASSIGN", "18  DECAY/TUNE SELECT", "19  LOOP/TRUNCATE",
            "20  DELETE SOUND", "21  1st SONG STEP", "22  MIDI PARAMETERS", "23  SPECIAL" }, 138, 86, 138, 12.6f);
    list ({ "1  CASSETTE", "2  DISK" }, 380, 161, 72, 12.6f);
    line ({ { 464, 104 }, { 464, 237 } }, ink, 2.4f);
    list ({ "1  SAVE SEQUENCES", "2  SAVE SOUNDS", "3  LOAD SEQUENCES", "4  LOAD SEGMENT#", "5  LOAD SOUNDS", "6  LOAD SOUND#", "7  VERIFY SEQUENCES", "8  VERIFY SOUNDS", "9  CATALOG", "0  FORMAT" }, 480, 111, 112, 13.2f);
    list ({ "1  INTERNAL", "2  MIDI", "3  SMPTE", "4  CLICK" }, 650, 161, 72, 12.6f);
    word ("SAMPLE", moduleX[3], 151);
    word ("GAIN", gainX, 151);
    list ({ "1  VU MODE", "2  ASSIGN VOICE", "3  LEVEL", "4  THRESHOLD SET", "5  SAMPLE LENGTH" }, 786, 176, 110, 12.6f);
    list ({ "6  RE-SAMPLE", "7  ARM SAMPLING", "9  FORCE SAMPLING" }, 920, 176, 116, 12.6f);
}

void Printer::programming() const
{
    word ("SONG", modeLampX + 14, 300, 6.6f, 1);
    word ("SEGMENT", modeLampX + 14, 340, 6.6f, 1);
    constexpr const char* above[] = { "TRIGGER", "REPEAT", "SUBSONG", "END", "INSERT", "DELETE" };
    constexpr const char* below[] = { "METRONOME", "SWING", "COPY", nullptr, nullptr, "ERASE" };
    for (int i = 0; i < 6; ++i)
    {
        word (above[i], column (i), 299.5f);
        if (below[i] != nullptr)
            word (below[i], column (i), 343);
    }
    pair ("TIME", "SIGNATURE", column (3), 348.0f);
    pair ("SEGMENT", "LENGTH", column (4), 348.0f);
    pair ("TEMPO", "CHANGE", column (6), 294.5f);
    pair ("AUTO", "CORRECT", column (6), 348.0f);
    pair ("MIX", "CHANGE", column (7), 294.5f);
    pair ("STEP", "PROGRAM", column (7), 348.0f);
}

void Printer::performance() const
{
    for (const auto& [s, y] : { std::pair { "TUNE/DECAY", performLamps[0] }, { "MIX", performLamps[1] }, { "MULTI MODE", performLamps[2] } })
        word (s, lampColumn + 14, y, 6.6f, 1);
    for (int b = 0; b < 4; ++b)
        word (juce::String (b + 1), lampColumn + 14, bankLamps[(size_t) b], 6.6f, 1);
    word ("SELECT", lampColumn + 14, keysY, 6.6f, 1);
    constexpr const char* above[] = { "HIHAT 1", "HIHAT 2", "HIHAT 3", "CLAPS 1", "CLAPS 2", "RIDE 1", "RIDE 2", "CRASH" };
    constexpr const char* below[][2] = { { "TOM 1", "BASS 1" }, { "TOM 2", "BASS 2" }, { "TOM 3", "SNARE 1" }, { "TOM 4", "SNARE 2" }, { "EL TOM 1", "EL SNARE 1" }, { "EL TOM 2", "EL SNARE 2" }, { "EL TOM 3", "RIM" }, { "EL TOM 4", "COWBELL" } };
    for (int i = 0; i < 8; ++i)
    {
        say (juce::String (i + 1), column (i), 517, 7.4f, Face::wide);
        pair (("USER " + juce::String (i + 1)).toRawUTF8(), above[i], column (i), 536);
        pair (below[i][0], below[i][1], column (i), 608.5f);
    }
    word ("TAP/REPEAT", tapX, 609);
    word ("RUN/STOP", runX, 609);
    word ("RECORD/EDIT", recordX, 609);
}

void Printer::master() const
{
    solid (1136, 80, 1380, 160, 4.0f, juce::Colour (0xff0b0c0f));       // the display's dark frame
    frame (1136, 80, 1380, 160, 4.0f, juce::Colour (0xff3a4054), 1.0f);
    word ("TEMPO", masterKeys[0], 211);
    word ("ENTER", masterKeys[3], 211);
    for (const int way : { -1, 1 })
    {
        const float x = way < 0 ? masterKeys[1] : masterKeys[2], y = 211;
        line ({ { x - 13, y }, { x + 13, y } }, ink, 2.2f);
        juce::Path head;
        const float tip = x + 15.0f * (float) way, back = x + 5.0f * (float) way;
        head.addTriangle (map.at (tip, y), map.at (back, y - 3.8f), map.at (back, y + 3.8f));
        g.setColour (ink);
        g.fillPath (head);
    }
    pair ("MIX", "VOLUME", mixX, 299);
    pair ("METRONOME", "VOLUME", metronomeX, 299);
    for (int i = 0; i < 9; ++i)
        word (juce::String (i + 1), padColumns[(size_t) (i % 3)], padRows[(size_t) (i / 3)] - 20.5f, 7.0f);
    word ("NO", padColumns[0], 453.5f);
    word ("0", padColumns[1], 454.5f, 7.0f);
    word ("YES", padColumns[2], 453.5f);
}

// The name in fat round strokes, each letter drawn with one pen.
void Printer::name (const juce::String& title, const juce::String& under) const
{
    constexpr float left = 30, top = 11, high = 27, pen = 6.6f;
    const auto letter = [] (juce::juce_wchar c, juce::Path& p) -> float // on a field one high, its pen's middle
    {
        switch (c)
        {
            case 'S':
                p.startNewSubPath (0.66f, 0.0f);
                p.lineTo (0.30f, 0.0f);
                p.cubicTo (-0.08f, 0.0f, -0.08f, 0.38f, 0.18f, 0.47f);
                p.lineTo (0.50f, 0.58f);
                p.cubicTo (0.74f, 0.68f, 0.70f, 1.0f, 0.40f, 1.0f);
                p.lineTo (0.0f, 1.0f);
                return 0.68f;
            case 'P':
                p.startNewSubPath (0.0f, 1.0f);
                p.lineTo (0.0f, 0.34f);
                p.cubicTo (0.0f, -0.10f, 0.70f, -0.10f, 0.70f, 0.32f);
                p.cubicTo (0.70f, 0.60f, 0.52f, 0.66f, 0.28f, 0.66f);
                return 0.70f;
            case '-':
                p.startNewSubPath (0.0f, 0.56f);
                p.lineTo (0.34f, 0.56f);
                return 0.34f;
            case '1':
                p.startNewSubPath (0.0f, 0.0f);
                p.lineTo (0.20f, 0.0f);
                p.lineTo (0.20f, 1.0f);
                return 0.20f;
            case '2':
                p.startNewSubPath (0.0f, 0.10f);
                p.cubicTo (0.16f, -0.06f, 0.66f, -0.10f, 0.66f, 0.26f);
                p.cubicTo (0.66f, 0.56f, 0.04f, 0.62f, 0.04f, 1.0f);
                p.lineTo (0.70f, 1.0f);
                return 0.70f;
            default: return 0.0f;
        }
    };
    juce::Path all;
    float x = left + pen * 0.5f;
    for (const auto c : title)
    {
        juce::Path one;
        const float wide = letter (c, one);
        if (one.isEmpty()) // another name is set in type
        {
            say (title, left, top + 0.5f * high, 19.0f, Face::heavy, navy, 1);
            x = left + lineOf (title, 19.0f, Face::heavy).getBoundingBox (0, -1, true).getWidth() + 8;
            all.clear();
            break;
        }
        const float tall = high - pen;
        all.addPath (one, juce::AffineTransform::scale (tall).translated (map.x (x), map.y (top + 0.5f * pen)));
        x += wide * tall + pen + 2.6f;
    }
    g.setColour (navy);
    g.strokePath (all, juce::PathStrokeType (pen, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    say (under, x + 12, top + high - 7.5f, 9.6f, Face::heavy, navy, 1);
}
} // namespace

void paint (juce::Graphics& g, const juce::String& title, const juce::String& underTitle)
{
    const Printer p (g);
    p.headings();
    p.modules();
    p.programming();
    p.performance();
    p.master();
    p.name (title, underTitle);
    PanelPrinter (g, picture, navy).mark (1392, 21);
}
} // namespace omega::sp12::print
