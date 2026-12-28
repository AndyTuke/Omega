#include "UI/NumberBox.h"
#include "UI/Theme.h"

#include <cmath>
#include <utility>

namespace omega::ui
{
NumberBox::NumberBox (Range r, StatusBar& bar) : range (r), status (bar), shown (r.lowest)
{
}

void NumberBox::show (double value, bool isLocked)
{
    const bool same = value == shown || (! std::isfinite (value) && ! std::isfinite (shown));
    if (same && isLocked == locked)
        return;
    shown = value;
    locked = isLocked;
    if (locked)
    {
        endTyping (false);
        if (std::exchange (dragging, false))
            gesture (false);
    }
    repaint();
}

juce::String NumberBox::text() const
{
    return (std::isfinite (shown) ? juce::String (shown, range.decimals) : juce::String ("---")) + " " + range.unit;
}

void NumberBox::paint (juce::Graphics& g)
{
    BarButton::drawDisplay (g, getLocalBounds().toFloat());
    if (isTyping())
        return;
    g.setColour (locked ? colour::textDim : hover || dragging ? colour::text : colour::accent);
    g.setFont (panelFont (size::titleFont));
    g.drawText (text(), getLocalBounds(), juce::Justification::centred, false);
}

void NumberBox::resized()
{
    if (field != nullptr)
        field->setBounds (getLocalBounds().reduced (4, 2));
}

void NumberBox::showHint()
{
    if (hint)
        status.show (hint());
}

void NumberBox::mouseEnter (const juce::MouseEvent&)
{
    hover = true;
    repaint();
    showHint();
}

void NumberBox::mouseExit (const juce::MouseEvent&)
{
    hover = false;
    repaint();
    status.show ({});
}

void NumberBox::change (double wanted)
{
    // Rounded to what is shown, so steps of 0.1 never drift.
    const double places = std::pow (10.0, range.decimals);
    const double value = juce::jlimit (range.lowest, range.highest, std::round (wanted * places) / places);
    if (value != shown)
    {
        shown = value;
        repaint();
        if (onChange)
            onChange (value);
    }
    showHint();
}

void NumberBox::mouseDown (const juce::MouseEvent& e)
{
    lastY = e.y;
    if (! locked && ! e.mods.isPopupMenu())
    {
        dragging = true;
        gesture (true);
    }
}

void NumberBox::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging)
        return;
    const int steps = (lastY - e.y) / size::numberDragStep;
    if (steps == 0)
        return;
    lastY -= steps * size::numberDragStep;
    change (shown + steps * (e.mods.isShiftDown() ? range.fineStep : range.step));
}

void NumberBox::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (dragging, false))
    {
        gesture (false);
        repaint();
    }
}

void NumberBox::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (locked || isTyping() || wheelScroll::passesOn (e))
    {
        Component::mouseWheelMove (e, wheel); // let the window scroll
        return;
    }
    // Windows turns the wheel sideways while Shift is held.
    const float turned = wheel.deltaY != 0.0f ? wheel.deltaY : wheel.deltaX;
    if (turned == 0.0f)
        return;
    gesture (true);
    change (shown + (turned > 0.0f ? 1 : -1) * (e.mods.isShiftDown() ? range.fineStep : range.step));
    gesture (false);
}

void NumberBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! locked && ! e.mods.isPopupMenu())
        startTyping();
}

void NumberBox::startTyping()
{
    if (isTyping())
        return;
    field = std::make_unique<juce::TextEditor>();
    field->setFont (panelFont (size::titleFont));
    field->setJustification (juce::Justification::centred);
    field->setColour (juce::TextEditor::backgroundColourId, juce::Colours::black);
    field->setColour (juce::TextEditor::textColourId, colour::text);
    field->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    field->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    field->setInputRestrictions (8, "0123456789.,");
    field->setText (std::isfinite (shown) ? juce::String (shown, range.decimals) : juce::String(), false);
    field->onReturnKey = [this] { endTyping (true); };
    field->onEscapeKey = [this] { endTyping (false); };
    field->onFocusLost = [this] { endTyping (true); };
    addAndMakeVisible (*field);
    resized();
    field->grabKeyboardFocus();
    field->selectAll();
    repaint();
}

void NumberBox::endTyping (bool accept)
{
    if (! isTyping())
        return;
    // Out of the way first: removing it takes its keyboard focus, which would come back here. It is still running the
    // callback that called this, so it goes once that is over. (Those callbacks do nothing once field is empty.)
    std::shared_ptr<juce::TextEditor> old (std::move (field));
    const auto typed = old->getText().replaceCharacter (',', '.');
    old->setVisible (false);
    juce::MessageManager::callAsync ([old] {});
    if (accept && typed.containsAnyOf ("0123456789"))
    {
        gesture (true);
        change (typed.getDoubleValue());
        gesture (false);
    }
    repaint();
    if (onTyped)
        onTyped();
}
} // namespace omega::ui
