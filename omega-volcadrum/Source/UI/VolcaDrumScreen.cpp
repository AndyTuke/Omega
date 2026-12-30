#include "UI/VolcaDrumScreen.h"

#include <map>

namespace omega::volcadrum
{
using namespace omega::ui;

namespace
{
const juce::Colour amber (0xffff9a3a), ghost (0x16ff9a3a);
constexpr int rowCounts[] = { numSources, numModulators, numShapes, 1 };
constexpr float letterHeight = 17.0f, letterWidth = 11.5f, letterStep = 18.5f;

// Fourteen bars: the frame clockwise from the top, the middle's left and right halves, then the six from the centre, clockwise from
// the upper left.
int barsOf (juce::juce_wchar c)
{
    enum { a = 1, b = 2, cc = 4, d = 8, e = 16, f = 32, g = 64, h = 128, nw = 256, n = 512, ne = 1024, se = 2048, s = 4096, sw = 8192 };
    static const std::map<juce::juce_wchar, int> letters {
        { '0', a | b | cc | d | e | f }, { '1', b | cc }, { '2', a | b | g | h | e | d }, { '3', a | b | h | cc | d }, { '4', f | g | h | b | cc }, { '5', a | f | g | h | cc | d },
        { '6', a | f | g | h | cc | d | e }, { '7', a | b | cc }, { '8', a | b | cc | d | e | f | g | h }, { '9', a | b | cc | d | f | g | h },
        { 'A', a | b | cc | e | f | g | h }, { 'B', a | b | cc | d | h | n | s }, { 'C', a | d | e | f }, { 'D', a | b | cc | d | n | s }, { 'E', a | d | e | f | g | h }, { 'F', a | e | f | g | h },
        { 'G', a | cc | d | e | f | h }, { 'H', b | cc | e | f | g | h }, { 'I', a | d | n | s }, { 'J', b | cc | d | e }, { 'K', e | f | g | ne | se }, { 'L', d | e | f }, { 'M', b | cc | e | f | nw | ne },
        { 'N', b | cc | e | f | nw | se }, { 'O', a | b | cc | d | e | f }, { 'P', a | b | e | f | g | h }, { 'Q', a | b | cc | d | e | f | se }, { 'R', a | b | e | f | g | h | se }, { 'S', a | cc | d | f | g | h },
        { 'T', a | n | s }, { 'U', b | cc | d | e | f }, { 'V', e | f | ne | sw }, { 'W', b | cc | e | f | sw | se }, { 'X', nw | ne | se | sw }, { 'Y', nw | ne | s }, { 'Z', a | d | ne | sw },
        { '-', g | h }, { '+', g | h | n | s }, { '/', ne | sw }, { '%', ne | sw | f | cc } };
    const auto found = letters.find (c);
    return found == letters.end() ? 0 : found->second;
}

void paintLetter (juce::Graphics& g, juce::Point<float> c, juce::juce_wchar what, bool point)
{
    const float w = letterWidth * 0.5f, h = letterHeight * 0.5f, in = 1.1f;
    const juce::Line<float> bars[] = { { -w, -h, w, -h }, { w, -h, w, 0 }, { w, 0, w, h }, { w, h, -w, h }, { -w, h, -w, 0 }, { -w, 0, -w, -h }, { -w, 0, 0, 0 }, { 0, 0, w, 0 },
                                       { -w, -h, 0, 0 }, { 0, -h, 0, 0 }, { w, -h, 0, 0 }, { 0, 0, w, h }, { 0, 0, 0, h }, { 0, 0, -w, h } };
    const int on = barsOf (what);
    for (int i = 0; i < 14; ++i)
    {
        g.setColour ((on >> i & 1) != 0 ? amber : ghost);
        const auto l = bars[i];
        const float length = l.getLength();
        const auto from = c + l.getPointAlongLine (in, 0.0f), to = c + l.getPointAlongLine (length - in, 0.0f);
        const auto lean = [&] (juce::Point<float> p) { return p.translated ((c.y - p.y) * 0.10f, 0.0f); };
        g.drawLine ({ lean (from), lean (to) }, 1.7f);
    }
    if (point)
    {
        g.setColour (amber);
        g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre (c.translated (letterStep * 0.5f - 1.0f, h)));
    }
}

// What the four-digit words of the shared panel are with more room and all the letters.
juce::String inFull (const juce::String& t)
{
    static const std::map<juce::String, juce::String> words { { "LoAd", "LOAD PRG" }, { "SAUE", "SAVE PRG" }, { "nnut", "MUTE" }, { "SoLo", "SOLO" }, { "JunP", "STEP JUMP" }, { "FuLL", "TOO LONG" }, { "CLr", "CLEARED" } };
    if (const auto found = words.find (t); found != words.end())
        return found->second;
    if (t.startsWith ("L."))
        return "LENGTH " + t.substring (2);
    if (t.startsWith ("ch."))
        return "CHAIN " + t.substring (3);
    if (t.startsWith ("Sq."))
        return "PRG " + t.substring (3);
    return t.toUpperCase();
}

// The drawings, in a box 1 by 1 whose middle is 0, 0.
juce::Path drawing (int row, int place)
{
    juce::Path p;
    const auto to = [&p] (std::initializer_list<juce::Point<float>> points)
    {
        bool first = true;
        for (const auto& q : points)
        {
            first ? p.startNewSubPath (q) : p.lineTo (q);
            first = false;
        }
    };
    const auto wave = [&p] (float from, float until, float size)
    {
        for (int i = 0; i <= 24; ++i)
        {
            const float t = (float) i / 24.0f;
            const juce::Point<float> q (from + t * (until - from), -size * std::sin (6.2831853f * t));
            i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
        }
    };
    switch (row)
    {
        case VolcaDrumScreen::sourceRow:
            if (place == sine)      wave (-0.40f, 0.40f, 0.30f);
            else if (place == saw)  to ({ { -0.35f, 0.3f }, { -0.35f, -0.3f }, { 0.35f, 0.3f }, { 0.35f, -0.3f } });
            else
            {
                // A filter's curve over the noise: up to the right, down to the right, or a hill
                if (place == highNoise)      to ({ { -0.42f, 0.32f }, { -0.18f, -0.28f }, { 0.42f, -0.28f } });
                else if (place == lowNoise)  to ({ { -0.42f, -0.28f }, { 0.18f, -0.28f }, { 0.42f, 0.32f } });
                else                         to ({ { -0.42f, 0.32f }, { -0.10f, -0.28f }, { 0.10f, -0.28f }, { 0.42f, 0.32f } });
                to ({ { -0.16f, 0.32f }, { -0.09f, 0.0f }, { -0.01f, 0.30f }, { 0.06f, -0.04f }, { 0.13f, 0.32f } });
            }
            break;
        case VolcaDrumScreen::modulatorRow:
            if (place == riseFall)       { p.startNewSubPath (-0.38f, 0.3f); p.lineTo (-0.38f, -0.32f); p.quadraticTo (-0.28f, 0.25f, 0.40f, 0.3f); }
            else if (place == oscillate) wave (-0.42f, 0.42f, 0.30f);
            else                         to ({ { -0.42f, 0.10f }, { -0.26f, 0.10f }, { -0.26f, -0.28f }, { -0.08f, -0.28f }, { -0.08f, 0.28f }, { 0.10f, 0.28f }, { 0.10f, -0.10f }, { 0.27f, -0.10f }, { 0.27f, 0.18f }, { 0.42f, 0.18f } });
            break;
        case VolcaDrumScreen::shapeRow:
            if (place == linear)           to ({ { -0.42f, 0.3f }, { -0.20f, -0.30f }, { 0.42f, 0.3f } });
            else if (place == exponential) { p.startNewSubPath (-0.42f, 0.3f); p.quadraticTo (-0.14f, 0.2f, -0.08f, -0.32f); p.quadraticTo (0.02f, 0.22f, 0.42f, 0.3f); }
            else                           to ({ { -0.42f, 0.3f }, { -0.36f, -0.28f }, { -0.20f, 0.12f }, { -0.14f, -0.28f }, { 0.02f, 0.12f }, { 0.08f, -0.28f }, { 0.42f, 0.3f } });
            break;
        default: break;
    }
    return p;
}
} // namespace

VolcaDrumScreen::VolcaDrumScreen (StatusBar& s, std::function<juce::String (int, int)> h, std::function<void (int)> turned, std::function<void (int, int)> picked)
    : DigitDisplay (s, [] { return juce::String(); }, std::move (turned)), bar (s), hintFor (std::move (h)), onPick (std::move (picked)) {}

juce::Rectangle<float> VolcaDrumScreen::boxOf (int row, int place) const
{
    const auto b = getLocalBounds().toFloat();
    if (row == guideRow)
        return { 0.60f * b.getWidth(), 0.36f * b.getHeight(), 0.36f * b.getWidth(), 0.56f * b.getHeight() };
    constexpr float across = 19.5f, down = 14.0f;
    return juce::Rectangle<float> (across, down).withCentre ({ 49.0f + 22.0f * (float) place, 0.46f * b.getHeight() + (float) row * 16.6f });
}

VolcaDrumScreen::Spot VolcaDrumScreen::spotAt (juce::Point<float> p) const
{
    for (int row = sourceRow; row <= guideRow; ++row)
        for (int i = 0; i < rowCounts[row]; ++i)
            if (boxOf (row, i).expanded (1.2f).contains (p))
                return { row, i };
    return {};
}

void VolcaDrumScreen::mouseMove (const juce::MouseEvent& e)
{
    const auto at = spotAt (e.position);
    bar.show (hintFor (at.row, at.place));
}

void VolcaDrumScreen::mouseDown (const juce::MouseEvent& e)
{
    const auto at = spotAt (e.position);
    onPick (at.row, at.place);
    bar.show (hintFor (at.row, at.place));
}

void VolcaDrumScreen::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a0c06), 0, 0, juce::Colour (0xff170603), 0, b.getHeight(), false));
    g.fillRoundedRectangle (b, 2.0f);

    // The line of letters, with points between them, in the middle
    const auto words = inFull (shown());
    const int letters = words.length() - words.retainCharacters (".").length();
    float x = b.getCentreX() - letterStep * 0.5f * (float) (letters - 1);
    for (int i = 0; i < words.length(); ++i)
        if (words[i] != '.')
        {
            if (words[i] != ' ')
                paintLetter (g, { x, 17.0f }, words[i], words[i + 1] == '.');
            x += letterStep;
        }
    g.setColour (amber);
    g.fillRect (juce::Rectangle<float> (8.0f, 29.5f, b.getWidth() - 16.0f, 1.0f));

    // What the layer is made of
    static constexpr const char* names[] = { "SRC", "MOD", "EG" };
    const int chosen[] = { sourceOf (sound), modulatorOf (sound), shapeOf (sound) };
    g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 12.0f, juce::Font::bold)).withHorizontalScale (0.85f));
    for (int row = sourceRow; row <= shapeRow; ++row)
    {
        g.setColour (amber);
        g.drawText (names[row], juce::Rectangle<float> (6.0f, 0, 28.0f, 14.0f).withCentre ({ 20.0f, boxOf (row, 0).getCentreY() }), juce::Justification::centredRight, false);
        for (int i = 0; i < rowCounts[row]; ++i)
        {
            const auto box = boxOf (row, i);
            g.setColour (amber.withAlpha (i == chosen[row] ? 1.0f : 0.42f));
            g.strokePath (drawing (row, i), juce::PathStrokeType (1.2f), juce::AffineTransform::scale (box.getWidth() * 0.82f, box.getHeight() * 0.92f).translated (box.getCentre()));
            if (i == chosen[row])
                g.drawRect (box, 1.0f);
        }
    }

    // The tube, or a string between two posts
    const auto guide = boxOf (guideRow, 0).reduced (4.0f, 9.0f);
    g.setColour (amber);
    if (isString)
    {
        for (const float at : { guide.getX(), guide.getRight() })
            g.fillRect (juce::Rectangle<float> (2.4f, guide.getHeight()).withCentre ({ at, guide.getCentreY() }));
        for (const float bow : { -0.42f, 0.0f, 0.42f })
        {
            juce::Path p;
            p.startNewSubPath (guide.getX(), guide.getCentreY());
            p.quadraticTo (guide.getCentreX(), guide.getCentreY() + 2.0f * bow * guide.getHeight(), guide.getRight(), guide.getCentreY());
            g.setColour (amber.withAlpha (juce::exactlyEqual (bow, 0.0f) ? 1.0f : 0.55f));
            g.strokePath (p, juce::PathStrokeType (juce::exactlyEqual (bow, 0.0f) ? 1.6f : 1.0f));
        }
    }
    else
    {
        const float end = 10.0f;
        g.fillEllipse (guide.withWidth (end));
        juce::Path p;
        p.startNewSubPath (guide.getX() + end * 0.5f, guide.getY());
        p.lineTo (guide.getRight() - end * 0.5f, guide.getY());
        p.addCentredArc (guide.getRight() - end * 0.5f, guide.getCentreY(), end * 0.5f, guide.getHeight() * 0.5f, 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
        p.lineTo (guide.getX() + end * 0.5f, guide.getBottom());
        g.strokePath (p, juce::PathStrokeType (1.2f));
        for (const float way : { -1.0f, 1.0f })
            for (int i = 1; i <= 2; ++i)
            {
                const float y = guide.getCentreY() + way * (guide.getHeight() * 0.5f + 2.6f * (float) i), half = guide.getWidth() * (0.32f - 0.10f * (float) i);
                g.setColour (amber.withAlpha (0.7f - 0.2f * (float) i));
                g.drawLine (guide.getCentreX() - half, y, guide.getCentreX() + half, y, 1.0f);
            }
    }
}
} // namespace omega::volcadrum
