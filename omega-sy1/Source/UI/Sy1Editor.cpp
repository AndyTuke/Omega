#include "UI/Sy1Editor.h"
#include "Audio/Sy1Engine.h"
#include "Plugin/Sy1Processor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

namespace omega::sy1
{
using namespace omega::ui;

namespace
{
// Every place is in the pixels of the owner's picture, 2000 wide; channel 2's are channel 1's moved right.
constexpr PictureMap picture { 40.0f, 0.0f, 0.757f, 1.024f };
constexpr float channelPitch = 942.0f, degree = juce::MathConstants<float>::pi / 180.0f;
constexpr float faderTop = 243.0f, faderBottom = 455.0f, faderMiddle = (faderTop + faderBottom) * 0.5f, faderTravel = (faderBottom - faderTop) * picture.scaleY;
constexpr float knobX = 173.0f, modeKnobSize = 56.0f, letterRight = 113.0f, jackRow = 97.0f, leverRow = 535.0f, leverPitch = 26.0f, holdX = 835.0f, holdLeverPitch = 56.0f;
constexpr float notesX = 1010.0f, notesRow = 604.0f, notesPitch = 19.0f;
const juce::Colour ink (0xffe9e3b8), orange (0xffff5a1f), black (0xff0b0b0c), red (0xffff2a12);

struct FaderPlace { ChannelKnob knob; float x; };
constexpr FaderPlace faderPlaces[] = { { tune, 271 }, { decay, 349 }, { width, 427 }, { sweepSpeed, 505 }, { sweepRange, 583 }, { lfoSpeed, 661 }, { lfoDepth, 739 }, { output, 931 } };

struct Jack { const char* id; bool output; float x; const char* name; };
constexpr Jack jacks[] =
{
    { "output1", true, 1030, "OUTPUT" }, { "tune1", false, 1111, "TUNE" }, { "trig1", false, 1192, "TRIG" },
    { "output2", true, 1353, "OUTPUT" }, { "tune2", false, 1435, "TUNE" }, { "trig2", false, 1516, "TRIG" },
    { "phones", true, 1677, "PHONES" }, { "mute", false, 1758, "MUTE" },
};
constexpr float senseX[numChannels] = { 1273, 1597 };

float letterRow (int mode) { return 282.0f + 27.0f * (float) mode; }
float letterAngle (int mode) { return -15.0f - 30.0f * (float) mode; }

// A word stretched to fill the box exactly, as the title is.
void printFilling (const PanelPrinter& p, const juce::String& text, float l, float t, float r, float b)
{
    juce::Path letters;
    p.lineOf (text, b - t, Face::wide).createPath (letters);
    const auto box = picture.box (l, t, r, b), from = letters.getBounds();
    letters.applyTransform (juce::AffineTransform::translation (-from.getX(), -from.getY())
                                .scaled (box.getWidth() / from.getWidth(), box.getHeight() / from.getHeight())
                                .translated (box.getPosition()));
    p.g.setColour (orange);
    p.g.fillPath (letters);
    p.g.strokePath (letters, juce::PathStrokeType (1.6f));
}

// Lines beside a name, as "- CH 1 -" has.
void printBetweenDashes (const PanelPrinter& p, const juce::String& text, float x, float y, float reach)
{
    p.say (text, x, y, 11.5f, Face::medium);
    for (const float side : { -1.0f, 1.0f })
        p.line ({ { x + side * reach, y }, { x + side * (reach - 16.0f), y } }, ink, 2.0f);
}

void printModes (const PanelPrinter& p, float left)
{
    const auto c = picture.at (left + knobX, faderMiddle);
    for (int m = 0; m < numModes; ++m)
    {
        const float y = letterRow (m);
        p.frame (left + letterRight - 28.0f, y - 13.5f, left + letterRight, y + 13.5f, 0.0f, ink, 2.0f);
        p.say (juce::String::charToString ((juce::juce_wchar) ('A' + m)), left + letterRight - 14.0f, y, 13.0f, Face::square);

        const float a = letterAngle (m) * degree, turn = std::abs ((float) m - 2.5f);
        juce::Path line;
        line.startNewSubPath (picture.at (left + letterRight, y));
        line.lineTo (c.x - (turn > 2.0f ? 14.0f : turn > 1.0f ? 31.0f : 39.0f), picture.y (y));
        line.lineTo (c + juce::Point<float> (std::sin (a), -std::cos (a)) * (modeKnobSize * 0.5f + 1.0f));
        p.g.setColour (ink);
        p.g.strokePath (line, juce::PathStrokeType (1.8f));
    }
}

void printScale (const PanelPrinter& p, float left, float from, float to)
{
    for (int i = 0; i <= 10; ++i)
    {
        const float y = faderBottom - (faderBottom - faderTop) * 0.1f * (float) i, in = i % 5 == 0 ? 0.0f : 7.0f;
        p.line ({ { left + from + in, y }, { left + to - in, y } }, ink, i % 5 == 0 ? 3.8f : 2.2f);
        if (i % 5 == 0)
            p.say (juce::String (i), left + from - 6.0f, y, 11.5f, Face::medium, ink, -1);
    }
}

void printChannel (const PanelPrinter& p, int channel)
{
    const float left = channelPitch * (float) channel;
    const auto say = [&] (const char* text, float x, float y, float capitals = 11.0f) { p.say (text, left + x, y, capitals, Face::medium); };

    p.frame (left + 72, 144, left + 987, 581, 0.0f, ink, 4.0f);
    printBetweenDashes (p, "CH " + juce::String (channel + 1), left + 153, 129, 40);

    // The cream bar, open where the names are.
    struct Name { const char* text; float x, half; };
    constexpr Name names[] = { { "OSC MODE", 153, 53 }, { "TUNE", 271, 29 }, { "DECAY", 349, 33 }, { "WIDTH", 427, 34 }, { "SWEEP", 543, 36 }, { "LFO", 700, 23 }, { "S/H", 835, 23 }, { "OUTPUT", 930, 41 } };
    float from = 72;
    for (const auto& n : names)
    {
        p.solid (left + from, 143, left + n.x - n.half, 165, 0.0f);
        p.solid (left + n.x - n.half, 141, left + n.x + n.half, 165, 0.0f, black.brighter (0.05f));
        p.say (n.text, left + n.x, 154, 10.6f, Face::medium);
        from = n.x + n.half;
    }
    p.solid (left + from, 143, left + 987, 165, 0.0f);

    say ("SPEED", 505, 194, 9.5f);
    say ("RANGE", 583, 194, 9.5f);
    say ("SPEED", 657, 194, 9.5f);
    say ("DEPTH", 742, 194, 9.5f);
    for (const float x : { 544.0f, 620.0f })
        p.line ({ { left + x - 5, 194 }, { left + x + 5, 194 } }, ink, 2.0f);

    printModes (p, left);
    printScale (p, left, 235, 775);
    printScale (p, left, 895, 967);
    for (const auto& f : faderPlaces)
        PanelPrinter::slot (p.g, picture.at (left + f.x, faderMiddle), faderTravel + 38.0f, 13.0f, false);

    // What hangs from a fader or a light, by a line broken where its name is.
    const auto hang = [&] (const char* text, float x, float top, float bottom)
    {
        p.line ({ { left + x, top }, { left + x, 494 } }, ink, 2.0f);
        p.line ({ { left + x, 513 }, { left + x, bottom } }, ink, 2.0f);
        say (text, x, 504);
    };
    hang (channel == 0 ? "CH 1 TRIG" : "CH 2 TRIG", 142, 484, 520);
    hang ("FINE", 271, 474, 520);
    hang ("OFF", 583, 474, 520);
    hang ("OFF", 739, 474, 520);
    say ("UP", 547, 563);
    say ("DOWN", 621, 563);
    for (const float x : { 583.0f, 739.0f })
        PanelPrinter::slot (p.g, picture.at (left + x, leverRow), 2.0f * leverPitch + 26.0f, 27.0f, true);
    juce::Path square, triangle;
    const auto s = picture.at (left + 703, 563), t = picture.at (left + 775, 563);
    square.startNewSubPath (s + juce::Point<float> (-10, 7));
    for (const auto& q : { juce::Point<float> (-5, 7), { -5, -7 }, { 5, -7 }, { 5, 7 }, { 10, 7 } })
        square.lineTo (s + q);
    triangle.startNewSubPath (t + juce::Point<float> (-10, 3));
    for (const auto& q : { juce::Point<float> (-4, -5), { 4, 6 }, { 10, -2 } })
        triangle.lineTo (t + q);
    p.g.setColour (ink);
    p.g.strokePath (square, juce::PathStrokeType (2.0f));
    p.g.strokePath (triangle, juce::PathStrokeType (2.0f));

    say ("ON", holdX, 296);
    say ("OFF", holdX, 418);
    PanelPrinter::slot (p.g, picture.at (left + holdX, 357), holdLeverPitch + 28.0f, 27.0f, false);
}

void printPanel (juce::Graphics& g, const omega::ProductInfo& product)
{
    const PanelPrinter p (g, picture, ink);
    p.mark (222, 70);
    printFilling (p, product.panelTitle, 319, 71, 755, 105);
    printFilling (p, product.panelLine1, 795, 79, 890, 105);
    for (int c = 0; c < numChannels; ++c)
        printChannel (p, c);

    printBetweenDashes (p, "CH 1", 1151, 28, 40);
    printBetweenDashes (p, "CH 2", 1475, 28, 40);
    for (const auto& j : jacks)
    {
        p.say (j.name, j.x, 52, 9.0f, Face::medium);
        const auto c = picture.at (j.x, 67.5f);
        const float up = j.output ? -1.0f : 1.0f;
        juce::Path mark;
        mark.addTriangle (c.x - 3.0f, c.y - 2.0f * up, c.x + 3.0f, c.y - 2.0f * up, c.x, c.y + 2.0f * up);
        g.setColour (ink);
        g.fillPath (mark);
    }
    for (const float x : senseX)
        p.say ("SENSE", x, 52, 9.0f, Face::medium);
    for (const float x : { 1313.0f, 1637.0f })
        p.line ({ { x, 46 }, { x, 118 } }, ink, 2.6f);
    p.say ("MIDI IN", 1872, 40, 10.5f, Face::medium);
    art::midiSocket (g, picture.at (1872, jackRow));

    // Ours: what a MIDI note does.
    p.say ("MIDI NOTES", notesX - 118, notesRow, 9.0f, Face::medium, ink, -1);
    p.say ("DRUMS", notesX - 42, notesRow, 9.0f, Face::medium, ink, -1);
    p.say ("PITCH", notesX + 42, notesRow, 9.0f, Face::medium, ink, 1);
    PanelPrinter::slot (g, picture.at (notesX, notesRow), notesPitch + 25.0f, 17.0f, true);

    for (const float x : { 700.0f, 1300.0f })
        for (const float y : { size::screwEdge, (float) size::panelHeight - size::screwEdge }) // the corners' are the family's
            art::screw (g, { picture.x (x), y }, size::screwRadius);
}
} // namespace

Sy1Editor::Sy1Editor (Sy1Processor& p) : PanelEditor (p), processor (p)
{
    hideTitle();
    paintExtras ([product = p.getProductInfo()] (juce::Graphics& g) { printPanel (g, product); });
    for (int c = 0; c < numChannels; ++c)
        addChannel (c);
    slide ("midiNotes", picture.spot (notesX, notesRow), 2, true, notesPitch,
           "DRUMS: note C1 (36) strikes channel 1 and D1 (38) channel 2. PITCH: notes play tunes, MIDI channel 2 on channel 2 and the rest on 1");
    addJacks();
    finish (538, 282);
}

void Sy1Editor::addChannel (int channel)
{
    const float left = channelPitch * (float) channel;
    const auto id = [channel] (const char* name) { return Sy1Processor::channelId (channel, name); };
    const auto idOf = [channel] (ChannelKnob k) { return juce::String (knobSpecs[channelKnob (channel, k)].id); };
    const auto spot = [left] (float x, float y) { return picture.spot (left + x, y); };

    const auto knobAt = spot (knobX, faderMiddle);
    auto& mode = knob (id ("mode"), "", knobAt.x, knobAt.y, (int) modeKnobSize);
    mode.setCap (black, ink);
    mode.setTravel ((360.0f + letterAngle (0)) * degree, (360.0f + letterAngle (numModes - 1)) * degree);

    for (const auto& f : faderPlaces)
    {
        const auto at = spot (f.x, faderMiddle);
        slimFader (idOf (f.knob), at.x, at.y, juce::roundToInt (faderTravel)).setLight (red, true);
    }
    for (const auto& at : { std::pair { fine, spot (271, leverRow) }, { sense, picture.spot (senseX[channel], jackRow) } })
        knob (idOf (at.first), "", at.second.x, at.second.y, 26);

    slide (id ("sweep"), spot (583, leverRow), 3, true, leverPitch, "each hit starts below the note and rises to it, stays on it, or starts above it and falls").setLever();
    slide (id ("lfo"), spot (739, leverRow), 3, true, leverPitch, "the slow wave that moves the pitch by LFO DEPTH: square, none or triangle").setLever();
    slide (id ("sampleHold"), spot (holdX, 357), 2, false, holdLeverPitch, "a random pitch at each step of the LFO, by LFO DEPTH").setLever();

    const auto trig = spot (142, leverRow), sounding = spot (142, 475), slow = spot (700, 194);
    auto& button = press (id ("trig"), "", trig.x, trig.y, LedButton::Look::black, colour::accent, 24);
    button.setBare().setHint ("TRIG: strike this channel. From MIDI, C1 (36) strikes channel 1 and D1 (38) channel 2", &status);
    lamp (sounding.x, sounding.y, red, [this, channel] { return processor.isSounding (channel); }, 14);
    lamp (slow.x, slow.y, red, [this, channel] { return processor.isLfoHigh (channel); }, 14);
}

void Sy1Editor::addJacks()
{
    const auto bay = Sy1Engine::makePatchBay();
    for (const auto& j : jacks)
    {
        const auto at = picture.at (j.x, jackRow);
        patchBay (bay, { { j.id, j.output, at.x, at.y, true } }, false);
    }
    setRoundJacks();
}
} // namespace omega::sy1
