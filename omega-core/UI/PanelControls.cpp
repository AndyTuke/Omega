#include "UI/PanelControls.h"

#include <utility>
#include "UI/OmegaLookAndFeel.h"
#include "UI/PanelArt.h"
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

void BarButton::drawDisplay (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (colour::knobRim);
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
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
    g.setColour (lit ? colour::accent : colour::text);
    g.setFont (panelFont (11.5f));
    g.drawFittedText (text, getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.7f);
}

void BarButton::mouseDown (const juce::MouseEvent& e)
{
    if (onDown && ! e.mods.isPopupMenu())
    {
        onDown();
        if (hint)
            status.show (hint());
    }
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

PanelKnob::PanelKnob (juce::AudioProcessorValueTreeState& state, const juce::String& id, StatusBar& bar, Kind kind)
    : parameter (state.getParameter (id)), status (bar)
{
    jassert (parameter != nullptr);
    setUp (kind);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
}

PanelKnob::PanelKnob (StatusBar& bar, Kind kind, std::function<void (double)> turnedTo) : status (bar)
{
    setUp (kind);
    slider.setRange (0.0, 1.0);
    slider.onValueChange = [this, turnedTo = std::move (turnedTo)] { turnedTo (slider.getValue()); };
}

void PanelKnob::setUp (Kind kind)
{
    slider.setSliderStyle (kind == Kind::knob ? juce::Slider::RotaryVerticalDrag : kind == Kind::faderUp ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal);
    slider.setSliderSnapsToMousePosition (false); // a fader moves when its cap is dragged, never by a stray click
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    slider.setMouseDragSensitivity (dragLength);
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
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

void PanelKnob::paintShadow (juce::Graphics& g) const
{
    if (! slider.isRotary())
        return; // a fader's cap draws its own
    const auto r = getLocalBounds().toFloat();
    OmegaLookAndFeel::drawKnobShadow (g, r.getCentre(), std::min (r.getWidth(), r.getHeight()) * 0.5f, slider);
}

void PanelKnob::setBody (OmegaLookAndFeel::Body body)
{
    slider.getProperties().set (OmegaLookAndFeel::bodyProperty, (int) body);
    slider.repaint();
}

void PanelKnob::setCap (juce::Colour cap, juce::Colour line, bool clear)
{
    slider.getProperties().set (OmegaLookAndFeel::capProperty, (juce::int64) cap.getARGB());
    slider.getProperties().set (OmegaLookAndFeel::capLineProperty, (juce::int64) line.getARGB());
    setBody (clear ? OmegaLookAndFeel::Body::clear : OmegaLookAndFeel::Body::capped);
}

void PanelKnob::setPointer (juce::Colour cap)
{
    slider.getProperties().set (OmegaLookAndFeel::capProperty, (juce::int64) cap.getARGB());
    setBody (OmegaLookAndFeel::Body::pointer);
}

void PanelKnob::setDrum (juce::Colour mark, bool black)
{
    slider.getProperties().set (OmegaLookAndFeel::capLineProperty, (juce::int64) mark.getARGB());
    setBody (black ? OmegaLookAndFeel::Body::blackDrum : OmegaLookAndFeel::Body::greyDrum);
}

void PanelKnob::setLight (juce::Colour light, bool lit)
{
    auto& p = slider.getProperties();
    const auto colour = (juce::int64) light.getARGB();
    if ((juce::int64) p.getWithDefault (OmegaLookAndFeel::capProperty, 0) == colour && (bool) p.getWithDefault (OmegaLookAndFeel::litProperty, false) == lit)
        return;
    p.set (OmegaLookAndFeel::capProperty, colour);
    p.set (OmegaLookAndFeel::litProperty, lit);
    slider.repaint();
}

void PanelKnob::setScale (OmegaLookAndFeel::Scale scale)
{
    slider.getProperties().set (OmegaLookAndFeel::scaleProperty, (int) scale);
    slider.repaint();
}

void PanelKnob::followTempo (double bpm)
{
    const bool changed = ! juce::approximatelyEqual (std::exchange (followed, bpm), bpm);
    if (changed)
        slider.setInterceptsMouseClicks (followed <= 0.0, followed <= 0.0);
    // A tempo in steps a second has no place for beats a minute: its knob stays where it is, and the words say it.
    if (followed > 0.0 && ! (parameter->getCurrentValueAsText().contains ("/s") || parameter->getName (60).contains ("per second")))
        slider.setValue (juce::jlimit (slider.getMinimum(), slider.getMaximum(), followed), juce::dontSendNotification);
    else if (changed)
        slider.setValue (parameter->convertFrom0to1 (parameter->getValue()), juce::dontSendNotification);
    if (changed && isMouseOver (true))
        announce();
}

void PanelKnob::announce()
{
    if (followed > 0.0)
    {
        status.show (parameter->getName (60) + ":  " + juce::String (followed, 1) + " BPM  |  the DAW's; it has its own again when it does not follow the DAW");
        return;
    }
    const auto more = note ? note() : juce::String();
    status.show ((describe ? describe() : parameter->getName (60) + ":  " + parameter->getCurrentValueAsText()) + (more.isEmpty() ? more : "  |  " + more));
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

art::Key LedButton::keyShape() const
{
    switch (look)
    {
        case Look::keyLeft:      return art::Key::left;
        case Look::keyRight:     return art::Key::right;
        case Look::keyWide:      return art::Key::wide;
        case Look::keyTall:      return art::Key::tall;
        case Look::keyBroad:     return art::Key::broad;
        case Look::keyBlock:     return art::Key::block;
        case Look::keySoft:      return art::Key::soft;
        case Look::framedPad:    return art::Key::framedPad;
        case Look::framedSquare: return art::Key::framedSquare;
        case Look::framedSmall:  return art::Key::framedSmall;
        case Look::framedMini:   return art::Key::framedMini;
        case Look::framedWide:   return art::Key::framedWide;
        case Look::framedBroad:  return art::Key::framedBroad;
        case Look::framedOblong: return art::Key::framedOblong;
        case Look::keyStep:      return art::Key::step;
        case Look::keyLamped:    return art::Key::lamped;
        case Look::touch:        return art::Key::touch;
        case Look::lettering:    return art::Key::lettering;
        default:                 return art::Key::square;
    }
}

LedButton& LedButton::setBare()
{
    const auto centre = getPosition() + buttonCentre().roundToInt();
    label = {};
    above = 0;
    const int width = (int) std::ceil (art::keyWidth (keyShape(), (float) diameter));
    setBounds (juce::Rectangle<int> (centre.x - width / 2, centre.y - diameter / 2 - 1, width, diameter + 2).expanded (margin));
    return *this;
}

LedButton& LedButton::setLook (Look newLook, int newDiameter)
{
    const auto centre = getPosition() + buttonCentre().roundToInt();
    const auto face = faceBounds();
    const bool withReadout = face.getHeight() > above + diameter + 2;
    look = newLook;
    diameter = newDiameter;
    margin = haloMargin (diameter);
    const bool key = look != Look::coloured && look != Look::black && look != Look::pad;
    const int keyed = (int) std::ceil (art::keyWidth (keyShape(), (float) diameter));
    const int width = isFramed() ? keyed : std::max (face.getWidth(), key ? keyed : diameter);
    above = printedOnKey() ? 0 : labelSpace;
    setBounds (juce::Rectangle<int> (centre.x - width / 2, centre.y - above - diameter / 2 - 1, width, above + diameter + 2 + (withReadout ? readoutSpace : 0))
                   .expanded (margin));
    repaint();
    return *this;
}

juce::Point<float> LedButton::buttonCentre() const
{
    return { (float) getWidth() * 0.5f, (float) (margin + above) + (float) diameter * 0.5f + 1.0f };
}

void LedButton::paintShadow (juce::Graphics& g) const
{
    const float r = (float) diameter * 0.5f;
    if (look == Look::coloured)
        art::colouredButtonShadow (g, buttonCentre(), r);
    else if (look == Look::black)
        art::blackButtonShadow (g, buttonCentre(), r);
    else if (look == Look::pad)
        art::padShadow (g, buttonCentre(), r);
    else if (look == Look::dome)
        art::domeButtonShadow (g, buttonCentre(), r);
    else
        art::keyShadow (g, buttonCentre(), (float) diameter, keyShape());
}

void LedButton::paint (juce::Graphics& g)
{
    // Drawn in the face's own coordinates; the margin round it takes the glow.
    g.setOrigin (margin, margin);
    const int faceWidth = getWidth() - 2 * margin;
    g.setColour (OmegaLookAndFeel::ink (*this));
    g.setFont (panelFont (size::labelFont));
    if (! printedOnKey())
        g.drawFittedText (label, 0, 0, faceWidth, labelSpace, juce::Justification::centred, 1, 0.8f);

    const auto c = buttonCentre() - juce::Point<float> ((float) margin, (float) margin);
    const float r = (float) diameter * 0.5f;
    const bool bright = lit || down;
    switch (look)
    {
        case Look::coloured:
            if (bright)
                art::glow (g, c, r * glowScale, colour);
            art::colouredButton (g, c, r, colour, bright);
            break;
        case Look::black:
            art::blackButton (g, c, r);
            if (bright)
            {
                art::glow (g, c, r * 0.8f, colour);
                art::glow (g, c, r * 0.8f, colour);
                g.setColour (colour);
                g.fillEllipse (juce::Rectangle<float> (r * 0.56f, r * 0.56f).withCentre (c));
                g.setColour (juce::Colours::white.withAlpha (strength::litCore));
                g.fillEllipse (juce::Rectangle<float> (r * 0.26f, r * 0.26f).withCentre (c));
            }
            break;
        case Look::pad:
            art::pad (g, c, r, colour, bright);
            break;
        case Look::dome:
            art::domeButton (g, c, down ? r * 0.97f : r);
            break;
        default:
            if (look == Look::keyStep)
            {
                art::key (g, c, (float) diameter, art::Key::step, down ? restColour.darker (0.25f) : restColour, false);
                art::lens (g, c.translated (0.0f, (float) diameter * -0.38f), 3.6f, lit ? colour : juce::Colour (0xff34302f), lit, 9.0f);
                break;
            }
            if (look == Look::keyLamped)
            {
                art::key (g, c, (float) diameter, art::Key::lamped, down ? restColour.darker (0.12f) : restColour, false);
                const auto window = juce::Rectangle<float> (14.0f, 4.2f).withCentre ({ 0.0f, -13.0f }) * ((float) diameter / 52.0f) + c;
                if (colour.isTransparent()) // it has no lamp
                {
                    g.setColour (restColour.interpolatedWith (juce::Colours::white, 0.75f));
                    g.fillRoundedRectangle (window.expanded (1.6f), 1.5f);
                    break;
                }
                if (lit)
                {
                    g.setColour (colour.withAlpha (strength::glow));
                    g.fillRoundedRectangle (window.expanded (2.0f), 2.5f);
                }
                g.setColour (lit ? colour : colour::keyWindowOff);
                g.fillRoundedRectangle (window, 0.8f);
                break;
            }
            if (look == Look::touch)
            {
                if (down)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.10f));
                    g.fillRoundedRectangle (juce::Rectangle<float> ((float) faceWidth, (float) diameter).withCentre (c), 2.0f);
                }
                if (hasLamp)
                    art::lens (g, c.translated (0.0f, (float) diameter * -0.36f), 4.2f, lit ? colour : colour::bitOff, lit, 15.0f);
                else if (lit)
                {
                    g.setColour (colour.withAlpha (0.30f));
                    g.fillRoundedRectangle (juce::Rectangle<float> ((float) faceWidth, (float) diameter).withCentre (c), 2.0f);
                }
                g.setColour (colour::keyInk);
                if (drawSign)
                    drawSign (g, c);
                break;
            }
            if (look == Look::lettering)
            {
                g.setColour (bright ? colour : restColour);
                g.setFont (juce::Font (juce::FontOptions ("Arial", 13.5f, juce::Font::bold))); // as the headings beside it
                g.drawText (label, juce::Rectangle<float> (94.0f, 16.0f).withCentre (c), juce::Justification::centred, false);
                break;
            }
            art::key (g, c, (float) diameter, keyShape(), bright ? colour : restColour, bright);
            if (isFramed())
                paintFramedName (g, c, bright);
            else if (drawSign)
                drawSign (g, c);
            else if (printedOnKey())
            {
                g.setColour (colour::keyInk);
                g.setFont (panelFont (size::keyFont));
                const auto room = juce::Rectangle<float> (art::keyWidth (keyShape(), (float) diameter) - 4.0f, (float) diameter).withCentre (c);
                g.drawFittedText (label, room.toNearestInt(), juce::Justification::centred, 1, 0.7f);
            }
            break;
    }

    if (readout.isNotEmpty())
    {
        g.setColour (OmegaLookAndFeel::readout (*this));
        g.setFont (panelFont (10.0f));
        g.drawText (readout, 0, above + diameter + 2, faceWidth, readoutSpace, juce::Justification::centred);
    }
}

void LedButton::paintFramedName (juce::Graphics& g, juce::Point<float> c, bool bright) const
{
    // A pad's number is dark, on its lit tab; other names are pale, on the black key.
    const bool tab = look == Look::framedPad;
    g.setColour (tab ? colour::keyInk : bright ? colour.interpolatedWith (juce::Colours::white, 0.6f) : colour::frameInk);
    if (drawSign)
        return drawSign (g, c);
    const float d = (float) diameter;
    const auto room = tab ? juce::Rectangle<float> (d * 0.48f, d * 0.19f).withCentre (c.translated (0.0f, -d * 0.379f))
                          : juce::Rectangle<float> (art::keyWidth (keyShape(), d) - 8.0f, d - 6.0f).withCentre (c);
    g.setFont (juce::Font (juce::FontOptions ("Bahnschrift SemiBold", size::frameFont, juce::Font::plain)).withHorizontalScale (0.90f));
    g.drawFittedText (label, room.toNearestInt(), juce::Justification::centred, label.containsChar ('\n') ? 2 : 1, 0.7f);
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
    const auto r = getLocalBounds().toFloat();
    const float whole = r.getWidth() * 0.5f;
    if (oblong)
    {
        const auto window = r.reduced ((float) halo).withSizeKeepingCentre (r.getWidth() - 2.0f * (float) halo, (r.getWidth() - 2.0f * (float) halo) * 0.7f);
        if (lit)
        {
            g.setColour (colour.withAlpha (strength::glow));
            g.fillRoundedRectangle (window.expanded ((float) halo), 3.0f);
        }
        g.setColour (lit ? colour : hasOwnUnlit ? unlit : colour::windowOff);
        g.fillRoundedRectangle (window, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (strength::panelEdgeShade));
        g.drawRoundedRectangle (window, 1.0f, 1.0f);
        return;
    }
    art::lens (g, r.getCentre(), whole - (float) halo - 1.0f, lit ? colour : unlit, lit, whole);
}

// ---------------------------------------------------------------- EndlessKnob

void EndlessKnob::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    if (drum)
        return OmegaLookAndFeel::drawDrumKnob (g, r.getCentre(), r.getWidth() * 0.5f, line, lineColour, true);
    if (pointer)
        return art::pointerKnob (g, r.getCentre(), r.getWidth() * 0.5f, line.value_or (0.0f), *capColour);
    if (capColour)
        return OmegaLookAndFeel::drawCappedKnob (g, r.getCentre(), r.getWidth() * 0.5f, line.value_or (0.0f), *capColour, line ? lineColour : juce::Colours::transparentBlack, clear);
    OmegaLookAndFeel::drawRingedKnob (g, r.getCentre(), r.getWidth() * 0.5f, line, colour::pointer);
}

void EndlessKnob::paintShadow (juce::Graphics& g) const
{
    const auto r = getLocalBounds().toFloat();
    if (drum)
        return art::drumKnobShadow (g, r.getCentre(), r.getWidth() * 0.5f);
    art::ringedKnobShadow (g, r.getCentre(), r.getWidth() * 0.5f);
}

void EndlessKnob::mouseDrag (const juce::MouseEvent& e)
{
    constexpr int pixelsPerStep = 8;
    const int steps = -e.getDistanceFromDragStartY() / pixelsPerStep;
    if (steps != used)
        turn (steps - used);
    used = steps;
}

void EndlessKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (! onTurn || wheelScroll::passesOn (e))
        Component::mouseWheelMove (e, wheel);
    else if (wheel.deltaY != 0.0f)
        turn (wheel.deltaY > 0.0f ? 1 : -1);
}

void EndlessKnob::turn (int steps)
{
    if (! onTurn)
        return;
    onTurn (steps);
    status.show (hint());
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
        art::lens (g, { 8.0f, cy }, 3.6f, on ? colour::accent : colour::accent.interpolatedWith (colour::ledOff, strength::lampOff), on, 7.0f);
        g.setColour (OmegaLookAndFeel::ink (*this));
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
        if (auto* panel = getParentComponent()) // the lever's shadow falls outside the switch
            panel->repaint (getBounds().expanded (art::shadowReach));
    }
}

juce::Point<float> ThreeWaySwitch::switchCentre() const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    return { switchX >= 0 ? (float) switchX : c.x, c.y };
}

namespace
{
art::Bat batAt (int positions, int position)
{
    return position == 0 ? art::Bat::up : positions == 3 && position == 1 ? art::Bat::middle : art::Bat::down;
}
} // namespace

void ThreeWaySwitch::paint (juce::Graphics& g)
{
    if (isLever)
        art::lever (g, switchCentre(), position == 0);
    else
        art::toggle (g, switchCentre(), batAt (positions, position));
}
void ThreeWaySwitch::paintShadow (juce::Graphics& g) const
{
    if (isLever)
        art::leverShadow (g, switchCentre(), position == 0);
    else
        art::toggleShadow (g, switchCentre(), batAt (positions, position));
}

void ThreeWaySwitch::setLever (juce::Point<int> centre)
{
    isLever = true;
    switchX = -1;
    setBounds (juce::Rectangle<int> (28, 92).withCentre (centre));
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

// ---------------------------------------------------------------- SlideSwitch

void SlideSwitch::paint (juce::Graphics& g)
{
    const float off = ((float) shown - (float) (positions - 1) * 0.5f) * pitch;
    const auto c = getLocalBounds().toFloat().getCentre();
    if (lever)
        return art::steelLever (g, c, across, shown, positions);
    if (toggle)
        return art::roundToggle (g, c, shown, positions);
    if (across)
        g.addTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi, c.x, c.y));
    art::slideCap (g, { c.x, c.y - off });
}

int SlideSwitch::nearest (juce::Point<float> p) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    return juce::jlimit (0, positions - 1, juce::roundToInt ((across ? p.x - c.x : c.y - p.y) / pitch + (float) (positions - 1) * 0.5f));
}

void SlideSwitch::pick (int position)
{
    if (position != shown)
        onPick (position);
    status.show (hint());
}

void SlideSwitch::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (wheelScroll::passesOn (e))
        Component::mouseWheelMove (e, wheel);
    else if (wheel.deltaY != 0.0f)
        pick (juce::jlimit (0, positions - 1, shown + (wheel.deltaY > 0.0f ? 1 : -1)));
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
        const bool shining = ! lit.isTransparent();
        art::lens (g, { cx, cy }, r, shining ? lit : inside ? colour::bitOff : colour::bitOff.darker (0.7f), shining, r * glowScale);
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
