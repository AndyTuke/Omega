#include "UI/CharacterScreen.h"
#include "UI/PixelScreen.h"

namespace omega::ui
{
CharacterScreen::CharacterScreen (int across, int down, std::span<const Sign> own, juce::Colour light, juce::Colour dark)
    : columns (across), rows (down), signs (own), ground (light), ink (dark), shown ((size_t) (across * down), ' ')
{
}

void CharacterScreen::show (const std::string& characters, int cursorAt)
{
    if (characters == shown && cursorAt == cursor)
        return;
    shown = characters;
    shown.resize ((size_t) (columns * rows), ' ');
    cursor = cursorAt;
    repaint();
}

void CharacterScreen::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient::vertical (ground.brighter (0.12f), area.getY(), ground.darker (0.10f), area.getBottom()));
    g.fillRect (area);

    // A character takes six dots across and nine and a half down, its gap included, with a margin round them all.
    const float w = area.getWidth() / (6.0f * (float) columns + 3.0f), h = area.getHeight() / (9.5f * (float) rows + 2.5f);
    juce::RectangleList<float> dark, faint;
    for (int i = 0; i < columns * rows; ++i)
    {
        const auto c = (unsigned char) shown[(size_t) i];
        const auto& shape = c < signs.size() ? signs[c] : PixelScreen::letter (c);
        const float x = area.getX() + (2.0f + 6.0f * (float) (i % columns)) * w, y = area.getY() + (2.0f + 9.5f * (float) (i / columns)) * h;
        for (int column = 0; column < 5; ++column)
            for (int row = 0; row < 8; ++row)
            {
                const bool on = (shape[(size_t) column] >> row & 1) != 0 || (row == 7 && i == cursor);
                (on ? dark : faint).addWithoutMerging ({ x + (float) column * w, y + (float) row * h, w * 0.88f, h * 0.90f });
            }
    }
    g.setColour (ink.withAlpha (0.045f)); // the dots that are off can just be seen
    g.fillRectList (faint);
    g.setColour (ink.withAlpha (0.16f)); // the crystal lies a little above its ground and throws a shadow
    g.fillRectList ([&] { auto shadow = dark; shadow.offsetAll (w * 0.45f, h * 0.45f); return shadow; }());
    g.setColour (ink);
    g.fillRectList (dark);
}
} // namespace omega::ui
