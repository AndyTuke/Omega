#include "UI/PanelControls.h"
#include "UI/OmegaLookAndFeel.h"
#include "UI/Theme.h"

namespace omega::ui
{
// ---------------------------------------------------------------- StatusBar

void StatusBar::show (const juce::String& text)
{
    if (forward != nullptr)
        forward->show (text);
    if (text != message)
    {
        message = text;
        repaint();
    }
}

void StatusBar::paint (juce::Graphics& g)
{
    g.setColour (colour::textDim);
    g.setFont (panelFont (13.0f, false));
    g.drawText (message, getLocalBounds().reduced (8, 0), juce::Justification::centredLeft);
}

// ---------------------------------------------------------------- Wheel scrolling

namespace wheelScroll
{
namespace
{
juce::uint32 lastScroll = 0;
} // namespace

void noteScrolled() { lastScroll = juce::Time::getMillisecondCounter(); }

bool isLatched()
{
    return lastScroll != 0 && juce::Time::getMillisecondCounter() - lastScroll < (juce::uint32) timing::wheelLatchMs;
}

bool passesOn (const juce::MouseEvent& e) { return isLatched() || e.mods.isCommandDown(); }
} // namespace wheelScroll

// ---------------------------------------------------------------- BarButton

BarButton::BarButton (const juce::String& t, StatusBar& bar)
    : text (t), status (bar)
{
}

void BarButton::setText (const juce::String& t)
{
    if (t != text)
    {
        text = t;
        repaint();
    }
}

void BarButton::drawBox (juce::Graphics& g, juce::Rectangle<float> r, bool isHover)
{
    g.setColour (isHover ? colour::barButtonHover : colour::barButton);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (colour::knobRim);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

void BarButton::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    drawBox (g, r, hover);
    if (drawFace)
    {
        drawFace (g, r);
        return;
    }
    g.setColour (colour::text);
    g.setFont (panelFont (11.5f));
    g.drawFittedText (text, getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.7f);
}

void BarButton::mouseUp (const juce::MouseEvent& e)
{
    if (onClick && getLocalBounds().contains (e.getPosition()) && ! e.mods.isPopupMenu())
        onClick();
    if (hint)
        status.show (hint());
}

void BarButton::mouseEnter (const juce::MouseEvent&)
{
    hover = true;
    repaint();
    if (hint)
        status.show (hint());
}

void BarButton::mouseExit (const juce::MouseEvent&)
{
    hover = false;
    repaint();
    status.show ({});
}

void BarButton::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (! onWheel || wheelScroll::passesOn (e))
    {
        Component::mouseWheelMove (e, wheel); // let the window scroll
        return;
    }
    if (wheel.deltaY != 0.0f)
        onWheel (wheel.deltaY > 0.0f ? 1 : -1);
    if (hint)
        status.show (hint());
}

// ---------------------------------------------------------------- PanelKnob

PanelKnob::PanelKnob (juce::AudioProcessorValueTreeState& state, const juce::String& id, StatusBar& bar)
    : parameter (state.getParameter (id)), status (bar)
{
    jassert (parameter != nullptr);
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    slider.setMouseDragSensitivity (220);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
}

void PanelKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    // Called as the slider's listener after the slider has had the wheel. Only a scrolling wheel
    // goes further up (the window scrolls); otherwise the knob has turned and that is all.
    if (wheelScroll::passesOn (e))
        Component::mouseWheelMove (e.getEventRelativeTo (this), wheel);
}

juce::Rectangle<int> PanelKnob::boundsFor (juce::Point<int> centre, int d)
{
    return { centre.x - d / 2, centre.y - d / 2, d, d };
}

void PanelKnob::announce()
{
    status.show (parameter->getName (60) + ":  " + parameter->getCurrentValueAsText());
}

void PanelKnob::mouseExit (const juce::MouseEvent&)
{
    status.show ({});
}

// ---------------------------------------------------------------- LedButton

LedButton::LedButton (const juce::String& text, juce::Colour c, Look l, int d)
    : label (text), colour (c), look (l), diameter (d), margin (haloMargin (d))
{
    setRepaintsOnMouseActivity (true);
}

void LedButton::setLit (bool on)
{
    if (lit != on)
    {
        lit = on;
        repaint();
    }
}

void LedButton::setReadout (const juce::String& text)
{
    if (readout != text)
    {
        readout = text;
        repaint();
    }
}

void LedButton::paint (juce::Graphics& g)
{
    // Drawn in the face's own coordinates; the margin round it takes the glow.
    g.setOrigin (margin, margin);
    const int faceWidth = getWidth() - 2 * margin;
    g.setColour (colour::text);
    g.setFont (panelFont (size::labelFont));
    g.drawFittedText (label, 0, 0, faceWidth, labelSpace, juce::Justification::centred, 1, 0.8f);

    const auto c = juce::Point<float> ((float) faceWidth * 0.5f, (float) labelSpace + (float) diameter * 0.5f + 1.0f);
    const float r = (float) diameter * 0.5f;

    switch (look)
    {
        case Look::coloured:
        {
            const bool bright = down || lit;
            if (bright)
            {
                g.setColour (colour.withAlpha (0.30f));
                g.fillEllipse (c.x - r * glowScale, c.y - r * glowScale, r * 2.0f * glowScale, r * 2.0f * glowScale);
            }
            g.setColour (juce::Colours::black);
            g.fillEllipse (c.x - r - ringEdge, c.y - r - ringEdge, (r + ringEdge) * 2.0f, (r + ringEdge) * 2.0f);
            g.setGradientFill (juce::ColourGradient (colour.brighter (bright ? 0.5f : 0.1f), c.x - r * 0.4f, c.y - r * 0.5f,
                                                     colour.darker (bright ? 0.1f : 0.5f), c.x + r, c.y + r, true));
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            break;
        }
        case Look::black:
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff303034), c.x - r * 0.5f, c.y - r * 0.6f,
                                                     juce::Colour (0xff050506), c.x + r, c.y + r, true));
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            g.setColour (colour::knobRim);
            g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.2f);
            if (lit || down)
            {
                g.setColour (colour.withAlpha (0.35f));
                g.fillEllipse (c.x - r * 0.7f, c.y - r * 0.7f, r * 1.4f, r * 1.4f);
                g.setColour (colour);
                g.fillEllipse (c.x - r * 0.28f, c.y - r * 0.28f, r * 0.56f, r * 0.56f);
            }
            break;
        }
        case Look::pad:
        {
            const bool bright = lit || down;
            g.setColour (juce::Colours::black);
            g.fillEllipse (c.x - r - padRing, c.y - r - padRing, (r + padRing) * 2.0f, (r + padRing) * 2.0f);
            g.setGradientFill (juce::ColourGradient (colour.brighter (bright ? 0.4f : 0.0f), c.x - r * 0.4f, c.y - r * 0.5f,
                                                     colour.darker (bright ? 0.2f : 0.55f), c.x + r, c.y + r, true));
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
            break;
        }
    }

    if (readout.isNotEmpty())
    {
        g.setColour (colour::accent);
        g.setFont (panelFont (10.0f));
        g.drawText (readout, 0, labelSpace + diameter + 2, faceWidth, readoutSpace, juce::Justification::centred);
    }
}

void LedButton::mouseDown (const juce::MouseEvent& e)
{
    down = true;
    repaint();
    if (onDown)
        onDown (e.mods.isPopupMenu() || e.mods.isShiftDown());
}

void LedButton::mouseUp (const juce::MouseEvent&)
{
    down = false;
    repaint();
    if (hintFor && status != nullptr && isMouseOver())
        status->show (hintFor());
    if (onUp)
        onUp();
}

void LedButton::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    // A button the wheel does nothing to, or a wheel that is scrolling the window, passes it on.
    if (! onWheel || wheelScroll::passesOn (e))
    {
        Component::mouseWheelMove (e, wheel);
        return;
    }
    if (wheel.deltaY != 0.0f)
        onWheel (wheel.deltaY > 0.0f ? 1 : -1);
}

void LedButton::mouseEnter (const juce::MouseEvent&)
{
    if (status != nullptr)
        status->show (hintFor ? hintFor() : hint.isNotEmpty() ? hint : label);
}

void LedButton::mouseExit (const juce::MouseEvent&)
{
    if (status != nullptr)
        status->show ({});
}

// ---------------------------------------------------------------- IndicatorLight

void IndicatorLight::setLit (bool on)
{
    if (lit != on)
    {
        lit = on;
        repaint();
    }
}

void IndicatorLight::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f + (float) halo);
    if (lit)
    {
        g.setColour (colour.withAlpha (0.3f));
        g.fillEllipse (r.expanded ((float) halo));
    }
    g.setColour (juce::Colours::black);
    g.fillEllipse (r);
    g.setColour (lit ? colour : colour::ledOff.brighter (0.2f));
    g.fillEllipse (r.reduced (1.5f));
}

// ---------------------------------------------------------------- ChoiceLamps

ChoiceLamps::ChoiceLamps (StatusBar& bar, juce::StringArray names, int height)
    : status (bar), labels (std::move (names)), rowHeight (height)
{
}

void ChoiceLamps::setSelected (int row)
{
    if (row == selected)
        return;
    selected = row;
    repaint();
}

void ChoiceLamps::paint (juce::Graphics& g)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        const bool on = i == selected;
        const float cy = (float) i * (float) rowHeight + (float) rowHeight * 0.5f;
        const juce::Rectangle<float> dot (4.0f, cy - 4.0f, 8.0f, 8.0f);
        if (on)
        {
            g.setColour (colour::accent.withAlpha (0.3f));
            g.fillEllipse (dot.expanded (2.0f));
        }
        g.setColour (juce::Colours::black);
        g.fillEllipse (dot);
        g.setColour (on ? colour::accent : colour::ledOff.brighter (0.2f));
        g.fillEllipse (dot.reduced (1.2f));
        g.setColour (colour::text);
        g.setFont (panelFont (9.5f, false));
        g.drawText (labels[i], 18, i * rowHeight, getWidth() - 18, rowHeight, juce::Justification::centredLeft, false);
    }
}

void ChoiceLamps::mouseDown (const juce::MouseEvent& e)
{
    const int row = e.y / rowHeight;
    if (row >= 0 && row < labels.size() && onPick)
        onPick (row);
}

// ---------------------------------------------------------------- ThreeWaySwitch

ThreeWaySwitch::ThreeWaySwitch (StatusBar& bar, int numPositions)
    : status (bar), positions (juce::jlimit (2, 3, numPositions))
{
    position = positions == 3 ? 1 : 0;
}

void ThreeWaySwitch::setPosition (int p)
{
    p = juce::jlimit (0, positions - 1, p);
    if (p != position)
    {
        position = p;
        repaint();
    }
}

void ThreeWaySwitch::paint (juce::Graphics& g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    if (switchX >= 0)
        c.x = (float) switchX;
    OmegaLookAndFeel::drawToggleSwitch (g, c, positions, position);
}

void ThreeWaySwitch::showStatus()
{
    const auto name = describe ? describe() : juce::String();
    status.show (name.isEmpty() ? hint : hint.isEmpty() ? name : name + "  |  " + hint);
}

void ThreeWaySwitch::choose (int p)
{
    p = juce::jlimit (0, positions - 1, p);
    if (p == position)
        return;
    setPosition (p);
    if (onChange)
        onChange (p);
    showStatus();
}

void ThreeWaySwitch::mouseDown (const juce::MouseEvent& e)
{
    choose (juce::jlimit (0, positions - 1, e.y * positions / std::max (1, getHeight())));
}

void ThreeWaySwitch::mouseDrag (const juce::MouseEvent& e)
{
    mouseDown (e);
}

void ThreeWaySwitch::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (wheelScroll::passesOn (e))
    {
        Component::mouseWheelMove (e, wheel);
        return;
    }
    if (wheel.deltaY != 0.0f)
        choose (position + (wheel.deltaY > 0.0f ? -1 : 1));
}

// ---------------------------------------------------------------- ButtonPulse

ButtonPulse::ButtonPulse (juce::AudioProcessorValueTreeState& state, const juce::String& id)
    : parameter (state.getParameter (id))
{
    jassert (parameter != nullptr);
}

ButtonPulse::~ButtonPulse()
{
    stopTimer();
}

void ButtonPulse::fire()
{
    if (isTimerRunning())
        return;
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost (1.0f);
    startTimer (70); // long enough to span a block at any usual buffer size
}

void ButtonPulse::timerCallback()
{
    stopTimer();
    parameter->setValueNotifyingHost (0.0f);
    parameter->endChangeGesture();
}

// ---------------------------------------------------------------- StepRow

StepRow::StepRow (std::function<std::uint32_t()> bankWord) : word (std::move (bankWord))
{
    setInterceptsMouseClicks (false, false); // only shows; the glow's margin must not take clicks
    shownWord = word();
    startTimerHz (30);
}

void StepRow::timerCallback()
{
    const auto w = word();
    if (w != shownWord)
    {
        shownWord = w;
        repaint();
    }
}

juce::Rectangle<int> StepRow::boundsFor (juce::Point<int> firstCentre)
{
    const int span = (int) std::ceil (7.0f * pitch);
    return { firstCentre.x - pad, firstCentre.y - pad, 2 * pad + span + 1, pad + below };
}

juce::Rectangle<int> StepRow::faceBounds() const
{
    const int span = (int) std::ceil (7.0f * pitch);
    const int edge = ledRadius + 1;
    return juce::Rectangle<int> (pad - edge, pad - edge, span + 2 * edge, edge + ledRadius + 10) + getPosition();
}

void StepRow::paint (juce::Graphics& g)
{
    const int length = (int) ((shownWord >> 24) & 0xf);
    const float r = (float) ledRadius;
    const float cy = (float) pad;

    for (int step = 0; step < 8; ++step)
    {
        const float cx = (float) pad + pitch * (float) step;
        const bool inside = step < length;
        const bool on = (shownWord >> step) & 1u;
        const bool play = (shownWord >> (8 + step)) & 1u;
        const bool write = (shownWord >> (16 + step)) & 1u;

        const auto lit = play ? colour::playHead : on ? colour::bitOn : juce::Colour();
        if (! lit.isTransparent())
        {
            g.setColour (lit.withAlpha (0.28f));
            g.fillEllipse (cx - r * glowScale, cy - r * glowScale, r * glowScale * 2.0f, r * glowScale * 2.0f);
        }
        g.setColour (juce::Colours::black);
        g.fillEllipse (cx - r - 1.0f, cy - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);
        g.setColour (lit.isTransparent() ? (inside ? colour::bitOff : colour::bitOff.darker (0.7f)) : lit);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        if (! lit.isTransparent())
        {
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.fillEllipse (cx - r * 0.45f, cy - r * 0.65f, r * 0.7f, r * 0.55f);
        }
        if (play && on) // the head is on a step that is on: keep both readable
        {
            g.setColour (colour::bitOn);
            g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 2.0f);
        }
        if (write)
        {
            g.setColour (colour::writeHead);
            g.fillEllipse (cx - 3.0f, cy + r + 3.0f, 6.0f, 6.0f);
        }
    }
}
} // namespace omega::ui
