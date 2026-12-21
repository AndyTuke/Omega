#include "UI/OmegaLookAndFeel.h"
#include "UI/Theme.h"

namespace omega::ui
{
OmegaLookAndFeel::OmegaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colour::window);
    setColour (juce::PopupMenu::backgroundColourId, colour::plate);
    setColour (juce::PopupMenu::textColourId, colour::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::plateEdge);
}

void OmegaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float position,
                                         float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto centre = bounds.getCentre();
    const float outer = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float body = outer * 0.74f;
    const float angle = startAngle + position * (endAngle - startAngle);

    // Tick ring: eleven marks over the sweep; a knob that is centred at zero gets its middle mark lit.
    const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const float inner = outer * (bipolar && i == 5 ? 0.80f : 0.86f);
        const juce::Point<float> from (centre.x + std::sin (a) * inner, centre.y - std::cos (a) * inner);
        const juce::Point<float> to (centre.x + std::sin (a) * outer, centre.y - std::cos (a) * outer);
        g.setColour (bipolar && i == 5 ? colour::accent : colour::textDim);
        g.drawLine ({ from, to }, outer > 30.0f ? 1.6f : 1.3f);
    }

    g.setGradientFill (juce::ColourGradient (colour::knobRim, centre.x - body * 0.4f, centre.y - body * 0.6f,
                                             colour::knobBody, centre.x + body * 0.5f, centre.y + body * 0.7f, false));
    g.fillEllipse (centre.x - body, centre.y - body, body * 2.0f, body * 2.0f);
    g.setColour (colour::knobBody);
    g.fillEllipse (centre.x - body * 0.84f, centre.y - body * 0.84f, body * 1.68f, body * 1.68f);

    const juce::Point<float> tip (centre.x + std::sin (angle) * body * 0.80f, centre.y - std::cos (angle) * body * 0.80f);
    const juce::Point<float> base (centre.x + std::sin (angle) * body * 0.30f, centre.y - std::cos (angle) * body * 0.30f);
    g.setColour (colour::pointer);
    g.drawLine ({ base, tip }, std::max (2.0f, outer * 0.07f));
}
} // namespace omega::ui
