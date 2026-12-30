#include "UI/PadGrid.h"

namespace omega::ui
{
PadGrid::PadGrid (StatusBar& s, int numColumns, int numRows, float size)
    : status (s), columns (numColumns), rows (numRows), padSize (size), colours ((size_t) (numColumns * numRows), juce::Colours::black) {}

juce::Rectangle<float> PadGrid::cell (int c, int r) const
{
    const float w = (float) getWidth() / (float) columns, h = (float) getHeight() / (float) rows;
    return { (float) c * w, (float) r * h, w, h };
}

bool PadGrid::padAt (juce::Point<int> p, int& c, int& r) const
{
    c = p.x * columns / std::max (1, getWidth());
    r = p.y * rows / std::max (1, getHeight());
    return getLocalBounds().contains (p) && c < columns && r < rows;
}

void PadGrid::setColour (int c, int r, juce::Colour colour)
{
    auto& now = colours[(size_t) (r * columns + c)];
    if (now == colour)
        return;
    now = colour;
    repaint (cell (c, r).getSmallestIntegerContainer());
}

void PadGrid::paint (juce::Graphics& g)
{
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
        {
            const auto whole = cell (c, r);
            if (! g.getClipBounds().toFloat().intersects (whole))
                continue;
            const auto pad = whole.withSizeKeepingCentre (padSize, padSize);
            const auto light = colours[(size_t) (r * columns + c)];
            const float strength = light.getBrightness();
            const float corner = padSize * 0.10f;

            // The light that falls on the panel round a lit pad, then its frame of light, and the dished top inside it.
            if (strength > 0.25f)
                for (int i = 3; i > 0; --i)
                {
                    g.setColour (light.withAlpha (0.07f * strength));
                    g.fillRoundedRectangle (pad.expanded ((float) i * 1.7f), corner + (float) i * 1.7f);
                }
            const auto frame = pad.reduced (padSize * 0.115f);
            const float thick = padSize * 0.075f;
            g.setColour (juce::Colour (0xff35434a)); // the window in it, unlit
            g.drawRoundedRectangle (frame, corner * 0.7f, thick);
            if (strength > 0.0f)
            {
                const auto full = light.withBrightness (1.0f);
                g.setColour (full.withMultipliedBrightness (0.55f).withAlpha (strength));
                g.drawRoundedRectangle (frame, corner * 0.7f, thick * 1.9f);
                g.setColour (full.interpolatedWith (juce::Colours::white, 0.25f * strength).withAlpha (strength));
                g.drawRoundedRectangle (frame, corner * 0.7f, thick);
            }
            const auto top = frame.reduced (thick * 0.9f);
            g.setGradientFill ({ juce::Colour (0xff0d1013).interpolatedWith (light, 0.10f * strength), top.getX(), top.getY(),
                                 juce::Colour (0xff181c20).interpolatedWith (light, 0.16f * strength), top.getRight(), top.getBottom(), false });
            g.fillRoundedRectangle (top, corner * 0.4f);
        }
}

void PadGrid::announce() { status.show (column >= 0 && hint ? hint (column, row) : juce::String()); }

void PadGrid::mouseDown (const juce::MouseEvent& e)
{
    if (! padAt (e.getPosition(), column, row))
        return;
    isDown = true;
    if (onDown)
        onDown (column, row, e.mods.isRightButtonDown());
    announce();
}

void PadGrid::mouseDrag (const juce::MouseEvent& e)
{
    int c = 0, r = 0;
    if (! isDown || e.mods.isRightButtonDown() || ! padAt (e.getPosition(), c, r) || (c == column && r == row))
        return;
    column = c;
    row = r;
    if (onDrag)
        onDrag (c, r);
    announce();
}

void PadGrid::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (isDown, false) && onUp)
        onUp();
}

void PadGrid::mouseMove (const juce::MouseEvent& e)
{
    int c = 0, r = 0;
    if (padAt (e.getPosition(), c, r) && (c != column || r != row))
    {
        column = c;
        row = r;
        announce();
    }
}

void PadGrid::mouseExit (const juce::MouseEvent&)
{
    column = row = -1;
    status.show ({});
}
} // namespace omega::ui
