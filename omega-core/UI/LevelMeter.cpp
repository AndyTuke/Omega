#include "UI/LevelMeter.h"
#include "UI/PanelArt.h"
#include "UI/Theme.h"

namespace omega::ui
{
LevelMeter::LevelMeter (StatusBar& s, juce::String n, std::function<Peaks()> t, std::function<float (float)> p, bool w)
    : status (s), name (std::move (n)), take (std::move (t)), place (std::move (p)), wide (w)
{
}

juce::Rectangle<int> LevelMeter::boundsFor (int x, int top, int bottom, bool wide)
{
    const int w = wide ? size::meterWindowWide : size::meterWindow;
    return juce::Rectangle<int> (x - w / 2, top - over, w, bottom - top + 2 * over).expanded (1); // 1: the window's edge
}

int LevelMeter::numLights() const
{
    return (int) (((float) (getHeight() - 2 * (over + 1)) + size::meterLightGap) / (size::meterLight + size::meterLightGap));
}

juce::Rectangle<float> LevelMeter::light (int side, int i) const
{
    const float bar = wide ? size::meterBarWide : size::meterBar, gap = wide ? 4.0f : 2.0f;
    const float x = (float) getWidth() * 0.5f + (side == 0 ? -gap * 0.5f - bar : gap * 0.5f);
    const float bottom = (float) (getHeight() - over - 1) - (float) i * (size::meterLight + size::meterLightGap);
    return { x, bottom - size::meterLight, bar, size::meterLight };
}

int LevelMeter::lightAt (float dB) const
{
    return dB <= silent ? 0 : juce::jlimit (0, numLights(), juce::roundToInt (place (dB) * (float) numLights()));
}

void LevelMeter::advance (double seconds)
{
    const auto peaks = take();
    const float fall = timing::meterFallDb * (float) seconds;
    for (int s = 0; s < 2; ++s)
    {
        auto& side = sides[(size_t) s];
        const float level = juce::Decibels::gainToDecibels (s == 0 ? peaks.first : peaks.second, silent);
        side.now = std::max (level, side.now - fall);
        side.heldFor += seconds;
        if (level >= side.held)
        {
            side.held = level;
            side.heldFor = 0.0;
        }
        else if (side.heldFor * 1000.0 > timing::meterHoldMs)
            side.held = std::max (side.now, side.held - fall);
        highest = std::max (highest, level);

        // Only the lights that changed are drawn again.
        const int lit = lightAt (side.now), mark = lightAt (side.held) - 1;
        const auto changed = [&] (int from, int to)
        {
            if (from > to)
                std::swap (from, to);
            if (to >= 0 && from != to)
                repaint (light (s, to).getUnion (light (s, std::max (0, from))).expanded (2.0f).getSmallestIntegerContainer());
        };
        changed (side.lit - 1, lit - 1);
        changed (side.mark, mark);
        side.lit = lit;
        side.mark = mark;
    }
    if (isMouseOver())
        status.show (hint());
}

void LevelMeter::restart()
{
    take();
    sides = {};
    highest = silent;
    repaint();
}

void LevelMeter::mouseDown (const juce::MouseEvent&)
{
    for (auto& s : sides)
    {
        s.held = s.now;
        s.heldFor = 0.0;
    }
    highest = std::max (sides[0].now, sides[1].now);
    repaint();
    status.show (hint());
}

juce::String LevelMeter::hint() const
{
    return name + " Meter:  " + (highest <= -100.0f ? juce::String ("silent") : "peak " + juce::String (highest, 1) + " dB") + "  |  click to clear the peak";
}

void LevelMeter::paint (juce::Graphics& g)
{
    art::meterWindow (g, getLocalBounds().toFloat().reduced (1.0f));
    const int n = numLights(), mid = lightAt (-12.0f), high = lightAt (-3.0f);
    const auto clip = g.getClipBounds().toFloat();
    for (int s = 0; s < 2; ++s)
    {
        const auto& side = sides[(size_t) s];
        for (int i = 0; i < n; ++i)
        {
            const auto r = light (s, i);
            if (! clip.intersects (r.expanded (2.0f)))
                continue;
            const auto c = i < mid ? colour::meterLow : i < high ? colour::meterMid : colour::meterHigh;
            if (i < side.lit || i == side.mark)
            {
                g.setColour (c.withAlpha (strength::glow * 0.4f));
                g.fillRoundedRectangle (r.expanded (1.2f), 1.5f);
                g.setColour (c);
                g.fillRoundedRectangle (r, 0.8f);
                g.setColour (c.interpolatedWith (juce::Colours::white, strength::litCore));
                g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.22f, r.getHeight() * 0.28f), 0.6f);
            }
            else
            {
                g.setColour (c.withAlpha (strength::meterUnlit));
                g.fillRoundedRectangle (r, 0.8f);
            }
        }
    }
}
} // namespace omega::ui
