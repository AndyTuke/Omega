#pragma once

#include "UI/OmegaLookAndFeel.h"
#include "UI/PanelArt.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

namespace omega::ui
{
// One line at the foot of the editor that says what the control under the mouse is and what it is
// set to (docs/design-ui-family.md: every control reports to the status bar).
// The wheel over a window that scrolls (Omega Rack): once a wheel gesture has started scrolling, a
// control the pointer passes over lets the wheel go on scrolling instead of taking it, until the
// wheel has been still for a moment (docs/rack/design-ui.md, "Zoom and scrolling").
namespace wheelScroll
{
void noteScrolled();      // the window has just scrolled with the wheel
bool isLatched();         // within timing::wheelLatchMs of the last wheel scroll
// A control passes this wheel on to the window: it is scrolling, or Ctrl is held (zoom).
bool passesOn (const juce::MouseEvent&);
} // namespace wheelScroll

class StatusBar : public juce::Component
{
public:
    void show (const juce::String& text);
    const juce::String& text() const noexcept { return message; }
    void paint (juce::Graphics&) override;
    // Every message also goes to another bar (a panel shown inside a window with one status bar).
    void forwardTo (StatusBar* other) { forward = other; }

private:
    juce::String message;
    StatusBar* forward = nullptr;
};

// A small button in the chrome round a panel (the preset bar, Omega Rack's bars and rails): a dark
// rounded box with its text, lighter under the mouse (docs/design-ui-family.md, "Bar buttons").
// Panel faces use LedButtons, never this.
class BarButton : public juce::Component
{
public:
    BarButton (const juce::String& text, StatusBar&);

    std::function<void()> onClick;
    std::function<void()> onDown; // on the press, for what is played in time
    std::function<void (int direction)> onWheel; // +1 up, -1 down
    std::function<void (juce::Graphics&, juce::Rectangle<float>)> drawFace; // in place of the text
    void setText (const juce::String&);
    void setLit (bool on) { if (on != lit) { lit = on; repaint(); } } // what it opens is open
    void setHint (std::function<juce::String()> f) { hint = std::move (f); }

    // The box every bar button and the preset bar's buttons draw.
    static void drawBox (juce::Graphics&, juce::Rectangle<float>, bool hover);
    static void drawDisplay (juce::Graphics&, juce::Rectangle<float>); // the black box a name or a number stands in

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    juce::String text;
    std::function<juce::String()> hint;
    StatusBar& status;
    bool hover = false, lit = false;
};

// A knob or a fader wired to one parameter. Its printed name is drawn by the panel, not by the knob, so the
// panel can put it wherever the original has it. Drag to turn, double-click for the default.
class PanelKnob : public juce::Component, public art::ShadowCaster
{
public:
    enum class Kind { knob, faderAcross, faderUp };
    PanelKnob (juce::AudioProcessorValueTreeState&, const juce::String& parameterId, StatusBar&, Kind = Kind::knob);
    // One of no parameter: it tells its owner where it is turned to, from 0 to 1. It needs a description.
    PanelKnob (StatusBar&, Kind, std::function<void (double)> turnedTo);
    void showValue (double from0to1) { slider.setValue (from0to1, juce::dontSendNotification); }
    // For the tempo: while this is not 0 the knob shows the DAW's tempo and cannot be turned. The editor calls it on its timer.
    void followTempo (double beatsPerMinute);
    bool isOf (const juce::String& parameterId) const { return parameter != nullptr && parameter->paramID == parameterId; }
    bool isBeingTurned() const { return slider.isMouseButtonDown(); }

    void resized() override { slider.setBounds (getLocalBounds()); }
    void mouseEnter (const juce::MouseEvent&) override { announce(); }
    void mouseDrag (const juce::MouseEvent&) override { announce(); }
    void mouseExit (const juce::MouseEvent&) override;
    // Heard from the slider (as its listener): the slider turns; only a wheel that is scrolling the
    // window goes on up to it.
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static juce::Rectangle<int> boundsFor (juce::Point<int> knobCentre, int diameter);
    void setBody (OmegaLookAndFeel::Body);
    void setNote (std::function<juce::String()> f) { note = std::move (f); } // said after the value in the status bar, when not empty
    void setDescription (std::function<juce::String()> f) { describe = std::move (f); } // its name and value, for one whose meaning changes
    void setStandard (double value) { slider.setDoubleClickReturnValue (true, value); } // where a double-click takes it, if not to the parameter's own default
    void setCap (juce::Colour cap, juce::Colour line, bool clear = false); // a flat cap of this colour, with a line on it; clear: all of it plastic, lit in that colour
    void setPointer (juce::Colour cap);                // a small cap in this colour, running out into a pointer, on a black foot
    void setDrum (juce::Colour mark, bool black);      // a tall drum, grey or black, with a mark at its edge
    void setLight (juce::Colour, bool lit);            // a slim fader's cap has a window with this light behind it
    void setScale (OmegaLookAndFeel::Scale); // what is printed round it
    // How far round it turns, in radians clockwise from the top; a full knob goes from 1.2 to 2.8 pi.
    void setTravel (float from, float to) { slider.setRotaryParameters (from, to, true); }
    // For a chooser whose places are not evenly spread: where each choice is, from 0 to 1 of the travel.
    void setStops (std::vector<double> places) { slider.stops = std::move (places); slider.repaint(); }
    // Ten times as far to drag, for small changes.
    void setFine (bool fine) { slider.setMouseDragSensitivity (fine ? 10 * dragLength : dragLength); }
    void setUpsideDown() { slider.upsideDown = true; slider.repaint(); } // an upright fader with its least at the top
    void paintShadow (juce::Graphics&) const override;

private:
    static constexpr int dragLength = 220; // pixels from one end of a knob to the other
    // A slider that leaves the wheel alone while the window is scrolling.
    struct KnobSlider : juce::Slider
    {
        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            if (! wheelScroll::passesOn (e))
                juce::Slider::mouseWheelMove (e, w);
        }
        double valueToProportionOfLength (double v) override
        {
            if (! stops.empty())
                return stops[(size_t) juce::jlimit (0, (int) stops.size() - 1, juce::roundToInt (v))];
            const double place = juce::Slider::valueToProportionOfLength (v);
            return upsideDown ? 1.0 - place : place;
        }
        double proportionOfLengthToValue (double place) override
        {
            if (! stops.empty())
                return (double) std::distance (stops.begin(), std::min_element (stops.begin(), stops.end(), [place] (double a, double b) { return std::abs (a - place) < std::abs (b - place); }));
            return juce::Slider::proportionOfLengthToValue (upsideDown ? 1.0 - place : place);
        }
        bool upsideDown = false;
        std::vector<double> stops;
    };

    void setUp (Kind);
    void announce();

    juce::RangedAudioParameter* parameter = nullptr;
    StatusBar& status;
    std::function<juce::String()> note, describe;
    double followed = 0.0; // beats a minute, 0: none
    KnobSlider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// A round button with its label above and an optional read-out below. What a click means is up to
// the owner: toggle, hold, press or cycle.
class LedButton : public juce::Component, public art::ShadowCaster
{
public:
    enum class Look
    {
        coloured,   // a lit coloured disc (LENGTH, BIT SHIFT, BIT FLIP): bright while pressed
        black,      // a black button with a small light that shows it is on (BUFFER, RESET, CHAIN SEQ)
        pad,        // a big round pad (TRIGGER, RUN / STOP)
        key,        // a grey rubber key, its name printed above it (the Mother-32's)
        keyLeft,    // ... shaped as an arrow
        keyRight,
        keyNamed,   // a key with its name printed on it (the Subharmonicon's)
        keyWide,    // ... and nearly twice as wide as high
        keyTall,    // hard plastic keys with a flat top: a step key, higher than wide
        keyBroad,   // ... wider than high
        keyBlock,   // ... square
        keySoft,    // a silicone key, nearly square, its name or sign printed on it
        keyStep,    // ... with a lamp in its top end, which lights instead of the key
        keyLamped,  // ... square, in a sloping surround
        touch,      // a flat pad printed on the panel's face, which the finger touches: only its lamp, and its sign, are the button's
        lettering,  // no key at all: its name on the panel, which can be clicked (the RD-9's ACCENT)
        framedPad,    // a black key in a frame that lights up, its name printed on it: big, with a tab for a number
        framedSquare, // ... big and square
        framedSmall,  // ... small and wide
        framedMini,   // ... small and square
        framedWide,   // ... as high as the small one, and wider
        framedBroad,  // ... as high as the square one, and wider
        framedOblong, // ... 90 x 50, in a thicker frame
        dome          // a big black dome with nothing on it
    };

    LedButton (const juce::String& label, juce::Colour colour, Look look, int diameter);

    LedButton& setLook (Look, int diameter); // changes a placed button; its centre stays. A key's diameter is its height

    std::function<void (bool secondary)> onDown; // secondary: right-click or shift-click
    std::function<void()> onUp;
    std::function<void (int direction)> onWheel;

    void setLit (bool);
    LedButton& setRestColour (juce::Colour c) { restColour = c; repaint(); return *this; } // a key's own colour, not lit
    void setLitColour (juce::Colour c) { if (c != colour) { colour = c; repaint(); } } // for a key that shows several things
    void setReadout (const juce::String&);   // small text under the button (a scale name, a count)
    void setHint (const juce::String& text, StatusBar* bar) { hint = text; hintFor = nullptr; status = bar; }
    // A hint that carries the current value; it is shown again after a click changes it.
    void setHint (std::function<juce::String()> text, StatusBar* bar) { hintFor = std::move (text); status = bar; }
    LedButton& setBare(); // the key alone, with no room over it for a name
    // A framed key's name, if it changes; or a sign drawn on it instead, in the middle of the key and the right colour.
    void setName (const juce::String& s) { if (label != s) { label = s; repaint(); } }
    std::function<void (juce::Graphics&, juce::Point<float> centre)> drawSign;
    void setLamp (bool has) { hasLamp = has; repaint(); } // a touch pad without one is lit all over, faintly

    static constexpr int labelSpace = 14;
    static constexpr int readoutSpace = 12;

    // The space round the button for what it draws outside its face (a lit glow, a pad's black ring),
    // so none of it is cut off. Clicks and the no-overlap rule use the face only.
    static constexpr float glowScale = 1.35f; // a lit coloured button's glow, as a multiple of its radius
    static constexpr float padRing = 3.0f;    // a pad's black ring outside the pad
    static constexpr float ringEdge = 1.5f;   // a coloured button's black ring outside the face
    static int haloMargin (int diameter)
    {
        const float r = (float) diameter * 0.5f;
        const float beyondFace = std::max ({ r * (glowScale - 1.0f), padRing, ringEdge });
        return (int) std::ceil (beyondFace) + 2; // +2: the face's own 1 px edge and anti-aliasing
    }
    // The bounds for a button whose disc is centred on centre, its label above it and its face width wide.
    static juce::Rectangle<int> boundsFor (juce::Point<int> centre, int diameter, int width, bool withReadout)
    {
        return juce::Rectangle<int> (centre.x - width / 2, centre.y - labelSpace - diameter / 2 - 1, width,
                                     labelSpace + diameter + 2 + (withReadout ? readoutSpace : 0))
            .expanded (haloMargin (diameter));
    }
    juce::Rectangle<int> faceBounds() const { return getBounds().reduced (margin); }
    bool hitTest (int x, int y) override { return getLocalBounds().reduced (margin).contains (x, y); }

    void paint (juce::Graphics&) override;
    void paintShadow (juce::Graphics&) const override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    juce::Point<float> buttonCentre() const;
    art::Key keyShape() const;
    bool isFramed() const { return art::isFramed (keyShape()); }
    bool hasLamp = true;
    bool printedOnKey() const { return look == Look::keyNamed || look == Look::keyWide || look == Look::keyStep || look == Look::keyLamped || look == Look::keySoft || look == Look::touch || look == Look::lettering || look == Look::dome || isFramed(); }
    void paintFramedName (juce::Graphics&, juce::Point<float> centre, bool bright) const;

    juce::String label, readout, hint;
    std::function<juce::String()> hintFor;
    juce::Colour colour, restColour { colour::keyGrey };
    Look look;
    int diameter, margin;
    int above = labelSpace; // the room over the button for its name
    bool lit = false, down = false;
    StatusBar* status = nullptr;
};

// A small round indicator light with no mouse action (the MIDI light, the RUN light).
class IndicatorLight : public juce::Component
{
public:
    explicit IndicatorLight (juce::Colour litColour) : colour (litColour) { setInterceptsMouseClicks (false, false); }
    void setLit (bool);
    void setOblong() { oblong = true; } // a small window level with the panel instead of a dome
    void setUnlit (juce::Colour c) { unlit = c; hasOwnUnlit = true; repaint(); } // clear plastic of a colour of its own while dark

    // A light of this diameter centred there, with room round it for its glow.
    static constexpr int halo = 2; // the lit glow reaches this far outside the light (paint)
    static juce::Rectangle<int> boundsFor (juce::Point<int> centre, int diameter)
    {
        return juce::Rectangle<int> (centre.x - diameter / 2, centre.y - diameter / 2, diameter, diameter).expanded (halo);
    }
    juce::Rectangle<int> faceBounds() const { return getBounds().reduced (halo); }
    void paint (juce::Graphics&) override;

private:
    juce::Colour colour, unlit { colour.interpolatedWith (omega::ui::colour::ledOff, strength::lampOff) };
    bool lit = false, oblong = false, hasOwnUnlit = false;
};

// A knob that turns without end and has no value of its own: it steps whatever the panel is showing. Drag up or down, or
// scroll. With a fixed line it is one that stands on the original but does nothing here.
class EndlessKnob : public juce::Component, public art::ShadowCaster
{
public:
    EndlessKnob (StatusBar& s, std::function<juce::String()> hintToShow, std::function<void (int steps)> turned)
        : status (s), hint (std::move (hintToShow)), onTurn (std::move (turned)) {}
    void setLine (float angle) { if (line != angle) { line = angle; repaint(); } }
    void setCap (juce::Colour cap, juce::Colour itsLine, bool isClear = false) { capColour = cap; lineColour = itsLine; clear = isClear; }
    void setPointer (juce::Colour cap) { capColour = cap; pointer = true; } // as PanelKnob::setPointer
    void setDrum (juce::Colour mark) { drum = true; lineColour = mark; } // a tall black one

    void paint (juce::Graphics&) override;
    void paintShadow (juce::Graphics&) const override;
    void mouseDown (const juce::MouseEvent&) override { used = 0; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    void turn (int steps);
    StatusBar& status;
    std::function<juce::String()> hint;
    std::function<void (int)> onTurn;
    std::optional<float> line;
    std::optional<juce::Colour> capColour;
    bool drum = false, clear = false, pointer = false;
    juce::Colour lineColour { colour::pointer };
    int used = 0; // steps of this drag already taken
};

// A column of small lights, each with its name beside it, showing which of a few choices is set
// (SEQ OCT, QUANTIZE). Click a light to choose it.
class ChoiceLamps : public juce::Component
{
public:
    ChoiceLamps (StatusBar&, juce::StringArray names, int rowHeight);

    std::function<void (int row)> onPick;
    void setSelected (int row);          // a row outside the list lights none
    void setHint (const juce::String& text) { hint = text; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    StatusBar& status;
    juce::StringArray labels;
    juce::String hint;
    int rowHeight = 14, selected = -1;
};

// A two- or three-position toggle switch (the ORDER switch, the DFAM's wave switches), drawn at the
// centre of its bounds. The bounds can be made larger than the switch so its printed position
// names are part of the target: click or drag to a position's share of the height, or scroll.
class ThreeWaySwitch : public juce::Component, public art::ShadowCaster
{
public:
    explicit ThreeWaySwitch (StatusBar&, int numPositions = 3);

    std::function<void (int position)> onChange; // 0 top, then down; 2 positions: 0 top, 1 bottom
    void setPosition (int);
    // What each position does, shown in the status bar after the switch's name and value.
    void setHint (const juce::String& text) { hint = text; }
    // "NAME:  value", read when the status bar is shown (after a change too, so it is current).
    void setDescription (std::function<juce::String()> f) { describe = std::move (f); }
    // Where the switch itself sits in this component when its bounds also cover its printed
    // names; the bounds' centre otherwise. The bounds stay centred on it vertically, since each
    // position's share of the height is where a click picks it.
    void setSwitchX (int xInComponent) { switchX = xInComponent; }
    // A thick lever in a slot of the panel's face instead of a toggle; two positions, no printed names of its own.
    void setLever (juce::Point<int> centre);

    void paint (juce::Graphics&) override;
    void paintShadow (juce::Graphics&) const override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { showStatus(); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    juce::Point<float> switchCentre() const;
    StatusBar& status;
    juce::String hint;
    std::function<juce::String()> describe;
    int switchX = -1;
    void showStatus();
    void choose (int);
    int positions = 3;
    int position = 1;
    bool isLever = false;
};

// A slide switch: a ridged cap in a slot of the panel's face, which is part of the face. Position 0 is at the bottom, or the
// left of one that goes across.
class SlideSwitch : public juce::Component
{
public:
    SlideSwitch (StatusBar& s, int numPositions, bool goesAcross, float positionPitch, std::function<void (int)> pick)
        : status (s), positions (numPositions), across (goesAcross), pitch (positionPitch), onPick (std::move (pick)) {}
    void show (int position) { if (position != shown) { shown = position; repaint(); } }
    void setHint (std::function<juce::String()> f) { hint = std::move (f); }
    void setLever() { lever = true; } // a steel lever leaning out of the slot instead of the cap; two or three positions
    void setToggle() { toggle = true; } // a round-collared toggle, for one that goes across; two or three positions

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { pick (nearest (e.position)); }
    void mouseDrag (const juce::MouseEvent& e) override { pick (nearest (e.position)); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    int nearest (juce::Point<float>) const;
    void pick (int);
    StatusBar& status;
    const int positions;
    const bool across;
    const float pitch;
    std::function<void (int)> onPick;
    std::function<juce::String()> hint;
    int shown = 0;
    bool lever = false, toggle = false;
};

// A parameter that acts when it goes from off to on (a panel button). Raising it holds it on long
// enough for the audio thread to see it in at least one block, then lets it go.
class ButtonPulse : private juce::Timer
{
public:
    ButtonPulse (juce::AudioProcessorValueTreeState&, const juce::String& parameterId);
    ~ButtonPulse() override;
    void fire();

private:
    void timerCallback() override;
    juce::RangedAudioParameter* parameter = nullptr;
};

// A row of eight lights for one bank of a sequencer: bits on, the play head, the write head, and
// steps beyond the sequence's length dimmed. The word is the one the processor publishes.
class StepRow : public juce::Component, private juce::Timer
{
public:
    explicit StepRow (std::function<std::uint32_t()> bankWord);

    static constexpr float pitch = 28.4f;   // between light centres
    static constexpr int ledRadius = 9;
    static constexpr float glowScale = 1.7f; // a lit light's glow, as a multiple of its radius

    // Room around the lights for the glow (and, below, the write-head dot), so nothing is cut off.
    static constexpr int pad = (int) (ledRadius * glowScale) + 2;
    static constexpr int below = pad > ledRadius + 10 ? pad : ledRadius + 10;

    // Bounds for a row whose first light is centred at firstCentre, glow included.
    static juce::Rectangle<int> boundsFor (juce::Point<int> firstCentre);
    // The lights and the write-head dots alone, for overlap checks (the glow may spill on the panel).
    juce::Rectangle<int> faceBounds() const;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    std::function<std::uint32_t()> word;
    std::uint32_t shownWord = 0;
};
} // namespace omega::ui
