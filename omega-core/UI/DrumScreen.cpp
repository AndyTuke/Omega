#include "UI/DrumScreen.h"

namespace omega::ui
{
namespace
{
const juce::Colour back { 0xff0d1012 }, lit { 0xffc4ecf4 }, faint { 0xff26343a }, beatShade { 0xff3a4d55 }, half { 0xff6f9aa6 }, playLight { 0xff7dffb0 };
} // namespace

void DrumScreen::show (const Shown& s)
{
    if (s == now)
        return;
    now = s;
    repaint();
}

void DrumScreen::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (all, 5.0f);
    g.setColour (juce::Colour (0xff3a3a3c));
    g.drawRoundedRectangle (all.reduced (0.6f), 5.0f, 1.2f);
    g.setColour (back);
    g.fillRect (all.reduced ((float) edge - 1.0f));

    if (now.settings.empty())
        paintSteps (g);
    else
        paintSettings (g);

    const auto bar = getLocalBounds().reduced (edge).removeFromBottom (barHeight);
    g.setColour (lit);
    g.fillRect (bar);
    g.setColour (back);
    g.setFont (panelFont (10.0f));
    g.drawText (now.left, bar.reduced (3, 0), juce::Justification::centredLeft, false);
    g.drawText (now.right, bar.reduced (3, 0), juce::Justification::centredRight, false);
}

void DrumScreen::paintSteps (juce::Graphics& g) const
{
    // The chosen drum first, large.
    for (int i = 0; i < now.notes.size(); ++i)
    {
        g.setColour (i == 0 ? lit : half);
        g.setFont (panelFont (i == 0 ? 11.0f : 9.0f));
        g.drawFittedText (now.notes[i], edge + 1, edge + 1 + i * 14, notesWidth - 4, 13, juce::Justification::centredLeft, 1, 0.6f);
    }
    const float gap = std::min (1.0f, grid.row * 0.25f);
    for (int v = 0; v < machine.numVoices; ++v)
        for (int i = 0; i < grid.steps; ++i)
        {
            const int step = now.page * grid.steps + i;
            if (step >= now.pattern.length)
                break;
            const auto box = juce::Rectangle<float> ((float) (edge + notesWidth + i * grid.cell), topOf (v), (float) grid.cell - 1.0f, grid.row - gap);
            const auto what = stepOf (now.pattern, v, step);
            g.setColour (what == Loudness::loud ? (step == now.playing ? playLight : lit)
                         : what == Loudness::soft ? (step == now.playing ? playLight : half)
                         : step == now.playing || v == now.voice ? beatShade
                         : step % now.pattern.stepsPerQuarter == 0 ? faint.brighter (0.25f) : faint);
            g.fillRect (box);
        }
    if (const int i = now.cursor - now.page * grid.steps; now.cursor >= 0 && i >= 0 && i < grid.steps)
    {
        g.setColour (juce::Colours::white);
        g.drawRect (juce::Rectangle<float> ((float) (edge + notesWidth + i * grid.cell) - 1.0f, topOf (now.voice) - 1.0f, (float) grid.cell + 1.0f, grid.row - gap + 2.0f), 1.0f);
    }
}

void DrumScreen::paintSettings (juce::Graphics& g) const
{
    const int wide = (width - 2 * edge) / columns, high = (height - 2 * edge - barHeight) / 2;
    for (int i = 0; i < (int) now.settings.size(); ++i)
    {
        const auto& s = now.settings[(size_t) i];
        auto area = juce::Rectangle<int> (edge + i % columns * wide, edge + i / columns * high, wide, high);
        auto name = area.removeFromBottom (11);
        if (i == now.chosen)
        {
            g.setColour (lit);
            g.fillRect (name.reduced (1, 0));
        }
        g.setColour (i == now.chosen ? back : lit);
        g.setFont (panelFont (9.5f));
        g.drawText (s.name, name, juce::Justification::centred, false);

        g.setColour (lit);
        const auto middle = area.toFloat().getCentre();
        if (s.turned >= 0.0f)
        {
            constexpr float r = 10.0f;
            g.drawEllipse (juce::Rectangle<float> (2.0f * r, 2.0f * r).withCentre (middle), 1.2f);
            const float a = juce::MathConstants<float>::pi * (-0.8f + 1.6f * s.turned);
            g.drawLine ({ middle, middle + juce::Point<float> (std::sin (a), -std::cos (a)) * r }, 1.4f);
        }
        else
        {
            const auto box = juce::Rectangle<float> ((float) wide - 6.0f, 16.0f).withCentre (middle);
            g.drawRect (box, 1.0f);
            g.setFont (panelFont (9.0f));
            g.drawFittedText (s.value, box.toNearestInt().reduced (1, 0), juce::Justification::centred, 1, 0.7f);
        }
    }
}

float DrumScreen::topOf (int voice) const
{
    return (float) edge + (float) voice * grid.row + (grid.group > 0 ? (float) (voice / grid.group) : 0.0f);
}

int DrumScreen::voiceAt (juce::Point<int> p) const
{
    if (now.settings.empty() && p.y >= edge)
        for (int v = 0; v < machine.numVoices; ++v)
            if ((float) p.y + 0.5f < topOf (v + 1))
                return v;
    return -1;
}

int DrumScreen::stepAt (juce::Point<int> p) const
{
    const int i = (p.x - edge - notesWidth) / grid.cell, step = now.page * grid.steps + i;
    return p.x >= edge + notesWidth && i < grid.steps && step < now.pattern.length ? step : -1;
}

int DrumScreen::settingAt (juce::Point<int> p) const
{
    const int wide = (width - 2 * edge) / columns, high = (height - 2 * edge - barHeight) / 2;
    if (p.x < edge || p.y < edge || p.x >= edge + columns * wide || p.y >= edge + 2 * high)
        return -1;
    const int i = (p.y - edge) / high * columns + (p.x - edge) / wide;
    return i < (int) now.settings.size() ? i : -1;
}

void DrumScreen::mouseDown (const juce::MouseEvent& e)
{
    if (const int s = settingAt (e.getPosition()); s >= 0)
        onSetting (s);
    else if (const int v = voiceAt (e.getPosition()); v >= 0)
    {
        if (const int step = stepAt (e.getPosition()); step >= 0)
            onStep (v, step, e.mods.isPopupMenu() || e.mods.isShiftDown());
        else
            onVoice (v);
    }
}

void DrumScreen::mouseMove (const juce::MouseEvent& e)
{
    if (const int s = settingAt (e.getPosition()); s >= 0)
        return status.show (now.settings[(size_t) s].name + ":  " + now.settings[(size_t) s].value + "  |  click it, then turn the wheel or press NO and YES");
    const int v = voiceAt (e.getPosition()), step = stepAt (e.getPosition());
    if (v < 0)
        status.show ({});
    else if (step < 0)
        status.show (juce::String (machine.voiceNames[v]).toUpperCase() + ": click to work on it");
    else
        status.show (juce::String (machine.voiceNames[v]).toUpperCase() + ", STEP " + juce::String (step + 1) + ": click for a loud hit, right-click for a soft one, again to take it off");
}

void DrumScreen::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (now.settings.empty() || wheelScroll::passesOn (e))
        Component::mouseWheelMove (e, wheel);
    else if (wheel.deltaY != 0.0f)
        onWheel (wheel.deltaY > 0.0f ? 1 : -1);
}
} // namespace omega::ui
