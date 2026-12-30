#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// The panels' photographic parts: pictures rendered from 3D models (tools/panel-art), placed by their
// centre. Sizes are given as the part's own radius in reference pixels. Message thread only.
namespace omega::ui::art
{
void bigKnob (juce::Graphics&, juce::Point<float> centre, float skirtRadius, float angle);   // its setting dots are the caller's
void smallKnob (juce::Graphics&, juce::Point<float> centre, float radius);                 // and its pointer line
void skirtedKnob (juce::Graphics&, juce::Point<float> centre, float skirtRadius);          // tall, on a wide thin skirt; its line too
void facetKnob (juce::Graphics&, juce::Point<float> centre, float skirtRadius, float angle); // black, sloped where it points: no line needed
void barKnob (juce::Graphics&, juce::Point<float> centre, float skirtRadius, float angle);   // a selector with a bar to hold, the same
void silverKnob (juce::Graphics&, juce::Point<float> centre, float skirtRadius, float angle, bool bar); // the last two in silver plastic
void ringedKnob (juce::Graphics&, juce::Point<float> centre, float footRadius);            // flat, black, with a bright edge; its line is the caller's
void ringedKnobShadow (juce::Graphics&, juce::Point<float> centre, float footRadius);
void cappedKnob (juce::Graphics&, juce::Point<float> centre, float footRadius, juce::Colour cap); // a black foot under a flat cap; its line too
void cappedKnobShadow (juce::Graphics&, juce::Point<float> centre, float footRadius);
void pointerKnob (juce::Graphics&, juce::Point<float> centre, float footRadius, float angle, juce::Colour cap); // a small cap with a pointer on a round black foot: no line needed
void clearKnob (juce::Graphics&, juce::Point<float> centre, float footRadius, juce::Colour light); // clear plastic lit from below; its shadow is the capped one's
void dialKnob (juce::Graphics&, juce::Point<float> centre, float footRadius); // a big matt black selector with a flat top; its lines are the caller's
void dialKnobShadow (juce::Graphics&, juce::Point<float> centre, float footRadius);
void drumKnob (juce::Graphics&, juce::Point<float> centre, float radius, bool black); // tall, grey or black, seen a little from the front
juce::Point<float> drumKnobCap (juce::Point<float> centre, float radius); // the middle of its flat cap; its mark is the caller's
void drumKnobShadow (juce::Graphics&, juce::Point<float> centre, float radius);
void facetKnobShadow (juce::Graphics&, juce::Point<float> centre, float skirtRadius);        // for both
void bigKnobShadow (juce::Graphics&, juce::Point<float> centre, float skirtRadius);
void smallKnobShadow (juce::Graphics&, juce::Point<float> centre, float radius);
void skirtedKnobShadow (juce::Graphics&, juce::Point<float> centre, float skirtRadius);

// A jack's nut sits at whatever angle it was tightened to: `which` (any number) picks one.
void jack (juce::Graphics&, juce::Point<float> centre, int which);
void jackShadow (juce::Graphics&, juce::Point<float> centre, int which);

void roundJack (juce::Graphics&, juce::Point<float> centre);  // a plain black ring instead of a nut, at its natural size
void roundJackShadow (juce::Graphics&, juce::Point<float> centre);
void midiSocket (juce::Graphics&, juce::Point<float> centre); // five holes in a bright ring, radius 28

enum class Bat { up, middle, down };
void toggle (juce::Graphics&, juce::Point<float> centre, Bat);
void toggleShadow (juce::Graphics&, juce::Point<float> centre, Bat);

// A thick lever in a slot of the panel's face, its slot centred here; and a slide switch's ridged cap, with its shadow.
void lever (juce::Graphics&, juce::Point<float> centre, bool up);
void leverShadow (juce::Graphics&, juce::Point<float> centre, bool up);
void slideCap (juce::Graphics&, juce::Point<float> centre);
// A bright steel lever leaning out of its slot, up and down or across; place 0 is at the bottom or the left. With its shadow.
void steelLever (juce::Graphics&, juce::Point<float> centre, bool across, int place, int places);
void roundToggle (juce::Graphics&, juce::Point<float> centre, int place, int places); // a toggle in a round collar, across; with its shadow

// A fader's cap with its shadow and the light it gives; upright: it travels up and down. Its slot is
// part of the panel's face.
void faderCap (juce::Graphics&, juce::Point<float> centre, bool upright);
// For a panel without a picture of its own: the slot a metal cap runs in, for a travel from top to bottom; and the smoked
// window a level meter shines through.
void faderSlot (juce::Graphics&, float centreX, float top, float bottom);
void meterWindow (juce::Graphics&, juce::Rectangle<float>);
void metalFaderCap (juce::Graphics&, juce::Point<float> centre, bool wide); // a drum machine's, upright, no light: a narrow black lever, or a wide metal bar

// A screw with its shadow.
void screw (juce::Graphics&, juce::Point<float> centre, float radius);

// Buttons. A lit one glows from inside; the light it throws round itself is glow().
void blackButton (juce::Graphics&, juce::Point<float> centre, float radius);
void colouredButton (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit);
void pad (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit);
void domeButton (juce::Graphics&, juce::Point<float> centre, float radius); // a big pebbled black dome in a sunken ring
void domeButtonShadow (juce::Graphics&, juce::Point<float> centre, float radius);
void blackButtonShadow (juce::Graphics&, juce::Point<float> centre, float radius);
void colouredButtonShadow (juce::Graphics&, juce::Point<float> centre, float radius);
void padShadow (juce::Graphics&, juce::Point<float> centre, float radius);

// A key of the given height. Rubber: 1.1 times as wide, 1.8 times as wide, or an arrow. Tall, broad, block: hard plastic
// with a flat top, 30 x 52, 52 x 30 and 52 x 52. Soft: silicone, 58 x 56. Step: 42 x 58, its top end low for a lamp. Framed: black in a frame that lights up, round it too; 58 square with a
// tab for a number, 58 square, 42 x 27, 27 square, 73 x 27, 73 x 58 and, in a thicker frame, 90 x 50.
enum class Key { square, wide, left, right, tall, broad, block, soft, step, lamped, lettering, touch, framedPad, framedSquare, framedSmall, framedMini, framedWide, framedBroad, framedOblong };
constexpr bool isFramed (Key k) { return k >= Key::framedPad; }
float keyWidth (Key, float height);
void key (juce::Graphics&, juce::Point<float> centre, float height, Key, juce::Colour, bool lit);
void keyShadow (juce::Graphics&, juce::Point<float> centre, float height, Key);

// A small domed light with its shadow, and the light it throws when lit, out to glowRadius.
void lens (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit, float glowRadius);
// Light thrown round something lit, fading to nothing at the radius.
void glow (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour);

// A cable's plug seen from above: a metal collar and a cap in the cable's colour, with its shadow.
void plug (juce::Graphics&, juce::Point<float> centre, juce::Colour);

// A walnut board down the left or right of r. yOrigin is r's height on the window above this
// component's top, so boards drawn by different components one under another join up.
void wood (juce::Graphics&, juce::Rectangle<float> r, bool leftSide, float yOrigin);
// A whole front panel, photographed without its controls: a picture built into the product (its Source/UI/Art), whose data
// stay for as long as the program runs. It is drawn filling r.
struct Face
{
    const char* data = nullptr;
    int size = 0;
};
void face (juce::Graphics&, const Face&, juce::Rectangle<float> r);
// The fine grain of the panel's satin black paint, over whatever colour is already in r.
void paintTexture (juce::Graphics&, juce::Rectangle<float> r);

// A control that stands up from the panel. A control can only draw inside its own bounds, so the panel
// draws the shadows, under every control.
struct ShadowCaster
{
    virtual ~ShadowCaster() = default;
    virtual void paintShadow (juce::Graphics&) const = 0; // in the control's own coordinates
};
// The shadows of every visible control at any depth in the panel, drawn in the panel's coordinates.
void paintShadows (juce::Graphics&, const juce::Component& panel);
// The furthest a shadow reaches past its control, in reference pixels.
inline constexpr int shadowReach = 45;
} // namespace omega::ui::art
