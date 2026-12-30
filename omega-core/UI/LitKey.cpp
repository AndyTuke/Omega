#include "UI/LitKey.h"

namespace omega::ui
{
void LitKey::setLight (juce::Colour f, juce::Colour a, juce::Colour b)
{
    if (f == frame && a == sign && b == second)
        return;
    frame = f;
    sign = a;
    second = b;
    repaint();
}

void LitKey::paint (juce::Graphics& g)
{
    const auto face = getLocalBounds().toFloat();
    if (isDown)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (face, 3.0f);
    }
    if (! frame.isTransparent())
    {
        const auto line = face.reduced (3.2f);
        const float strength = frame.getBrightness();
        g.setColour (frame.withAlpha (0.16f * strength));
        g.drawRoundedRectangle (line, 2.4f, 5.0f);
        g.setColour (frame);
        g.drawRoundedRectangle (line, 2.0f, 1.8f);
    }
    if (drawSigns)
        drawSigns (g, face, sign, second);
}

void LitKey::mouseDown (const juce::MouseEvent& e)
{
    isDown = true;
    if (onDown)
        onDown (e.mods.isRightButtonDown());
    announce();
    repaint();
}

void LitKey::mouseDrag (const juce::MouseEvent& e)
{
    if (isDown && onDrag && ! e.mods.isRightButtonDown())
        onDrag (e.getPosition());
}

void LitKey::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (isDown, false) && onUp)
        onUp();
    repaint();
}

bool TurningKnob::hitTest (int x, int y)
{
    const auto c = getLocalBounds().getCentre();
    return c.getDistanceFrom ({ x, y }) * 2 <= getWidth();
}

void TurningKnob::turn (int by)
{
    if (by != 0 && onTurn)
        onTurn (by);
    announce();
}

void TurningKnob::mouseDown (const juce::MouseEvent&)
{
    turned = 0;
    hasTurned = false;
}

void TurningKnob::mouseDrag (const juce::MouseEvent& e)
{
    const int now = (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / pixelsPerClick, by = now - turned;
    turned = now;
    hasTurned = hasTurned || by != 0;
    if (by != 0)
        turn (by);
}

void TurningKnob::mouseUp (const juce::MouseEvent&)
{
    if (! hasTurned && onPush)
        onPush();
    announce();
}

void TurningKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (wheelScroll::passesOn (e))
        return Component::mouseWheelMove (e, w);
    wheel += (w.isReversed ? -w.deltaY : w.deltaY) * (w.isSmooth ? 8.0f : 4.0f); // a notch is about a quarter
    const int by = (int) wheel;
    wheel -= (float) by;
    turn (by);
}
} // namespace omega::ui
