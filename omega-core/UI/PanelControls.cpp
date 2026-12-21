#include "UI/PanelControls.h"
#include "UI/Theme.h"

namespace omega::ui
{
namespace
{
juce::Font labelFont (float size = size::labelFont) { return juce::Font (juce::FontOptions (size)); }
} // namespace

// ---------------------------------------------------------------- StatusBar

void StatusBar::show (const juce::String& text)
{
    if (text != message)
    {
        message = text;
        repaint();
    }
}

void StatusBar::paint (juce::Graphics& g)
{
    g.setColour (colour::textDim);
    g.setFont (labelFont (12.0f));
    g.drawText (message, getLocalBounds().reduced (8, 0), juce::Justification::centredLeft);
}

// ---------------------------------------------------------------- PanelKnob

PanelKnob::PanelKnob (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& text,
                      int knobDiameter, StatusBar& bar)
    : parameter (state.getParameter (id)), status (bar), label (text), diameter (knobDiameter)
{
    jassert (parameter != nullptr);
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    slider.setMouseDragSensitivity (220);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
}

juce::Rectangle<int> PanelKnob::boundsFor (juce::Point<int> centre, int d, const juce::String& text)
{
    // Wide enough for the label, which is drawn inside the component and would otherwise be clipped.
    const int width = std::max ({ d, 64, (int) (6.4f * (float) text.length()) + 8 });
    return { centre.x - width / 2, centre.y - d / 2, width, d + size::labelHeight };
}

void PanelKnob::resized()
{
    slider.setBounds (getWidth() / 2 - diameter / 2, 0, diameter, diameter);
}

void PanelKnob::paint (juce::Graphics& g)
{
    g.setColour (colour::text);
    g.setFont (labelFont());
    g.drawText (label, 0, diameter, getWidth(), size::labelHeight, juce::Justification::centred);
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

LedButton::LedButton (const juce::String& text, juce::Colour litColour, int ledDiameter)
    : label (text), colour (litColour), led (ledDiameter)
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
    const auto centre = juce::Point<float> ((float) getWidth() * 0.5f, (float) led * 0.5f + 1.0f);
    const float r = (float) led * 0.5f;

    g.setColour (colour::knobBody);
    g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
    g.setColour (colour::knobRim);
    g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.5f);

    const float inner = r * 0.62f;
    if (lit)
    {
        g.setColour (colour.withAlpha (0.28f));
        g.fillEllipse (centre.x - r * 0.95f, centre.y - r * 0.95f, r * 1.9f, r * 1.9f);
    }
    g.setColour (lit ? colour : colour::ledOff);
    g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);
    if (down)
    {
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillEllipse (centre.x - inner, centre.y - inner, inner * 2.0f, inner * 2.0f);
    }

    g.setColour (colour::text);
    g.setFont (labelFont());
    g.drawText (label, 0, led + 2, getWidth(), size::labelHeight - 2, juce::Justification::centred);
    if (readout.isNotEmpty())
    {
        g.setColour (colour::accent);
        g.setFont (labelFont (10.0f));
        g.drawText (readout, 0, led + size::labelHeight, getWidth(), size::labelHeight - 3, juce::Justification::centred);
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
    if (onUp)
        onUp();
}

void LedButton::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (onWheel && wheel.deltaY != 0.0f)
        onWheel (wheel.deltaY > 0.0f ? 1 : -1);
}

void LedButton::mouseEnter (const juce::MouseEvent&)
{
    if (status != nullptr)
        status->show (hint.isNotEmpty() ? hint : label);
}

void LedButton::mouseExit (const juce::MouseEvent&)
{
    if (status != nullptr)
        status->show ({});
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

StepRow::StepRow (std::function<std::uint32_t()> bankWord, std::function<std::uint32_t()> triggerCount)
    : word (std::move (bankWord)), triggers (std::move (triggerCount))
{
    shownWord = word();
    shownTriggers = triggers();
    startTimerHz (30);
}

void StepRow::timerCallback()
{
    const auto w = word();
    const auto t = triggers();
    bool changed = w != shownWord;
    if (t != shownTriggers)
    {
        flashUntil = juce::Time::getMillisecondCounter() + 90;
        changed = true;
    }
    if (flashUntil != 0 && juce::Time::getMillisecondCounter() > flashUntil)
    {
        flashUntil = 0;
        changed = true;
    }
    shownWord = w;
    shownTriggers = t;
    if (changed)
        repaint();
}

void StepRow::paint (juce::Graphics& g)
{
    const int length = (int) ((shownWord >> 24) & 0xf);
    const float pitch = (float) (getWidth() - 34) / 8.0f;
    const float r = 8.0f;

    for (int step = 0; step < 8; ++step)
    {
        const float cx = pitch * ((float) step + 0.5f);
        const float cy = (float) getHeight() * 0.5f;
        const bool inside = step < length;
        const bool on = (shownWord >> step) & 1u;

        g.setColour (colour::knobBody);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (on ? colour::accent : (inside ? colour::ledOff : colour::ledOff.darker (0.6f)));
        g.fillEllipse (cx - r + 3.0f, cy - r + 3.0f, r * 2.0f - 6.0f, r * 2.0f - 6.0f);

        if ((shownWord >> (8 + step)) & 1u)
        {
            g.setColour (colour::playHead);
            g.drawEllipse (cx - r - 2.0f, cy - r - 2.0f, r * 2.0f + 4.0f, r * 2.0f + 4.0f, 2.0f);
        }
        if ((shownWord >> (16 + step)) & 1u)
        {
            g.setColour (colour::writeHead);
            g.fillEllipse (cx - 3.0f, cy + r + 3.0f, 6.0f, 6.0f);
        }
    }

    // Trigger light at the row's end: flashes when this sequencer's step sounds.
    const float tx = (float) getWidth() - 14.0f, ty = (float) getHeight() * 0.5f;
    g.setColour (colour::knobBody);
    g.fillEllipse (tx - 6.0f, ty - 6.0f, 12.0f, 12.0f);
    g.setColour (flashUntil != 0 ? colour::cableGate : colour::ledOff);
    g.fillEllipse (tx - 4.0f, ty - 4.0f, 8.0f, 8.0f);
}
} // namespace omega::ui
