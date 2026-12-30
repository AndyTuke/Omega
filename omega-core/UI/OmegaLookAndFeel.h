#pragma once

#include <optional>

#include "UI/PanelArt.h"
#include "UI/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace omega::ui
{
// The one look every Omega control shares: black knobs with a tick ring and a pointer, and the panel they stand on.
class OmegaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum class Body { automatic, skirted, slim, facet, bar, facetRed, barRed, silver, silverBar, ringed, endless, block, chrome, capped, clear, pointer, greyDrum, blackDrum, dial }; // see drawRingedKnob
    static inline const juce::Identifier bodyProperty { "omegaBody" }, capProperty { "omegaCap" }, capLineProperty { "omegaCapLine" }, litProperty { "omegaLit" };

    OmegaLookAndFeel();

    // What the panel is printed with: white on the black ones. A panel painted another colour sets its own on its
    // content (PanelEditor::setInk), and every control on it follows.
    enum ColourIds { inkColourId = 0x20660001, paperColourId = 0x20660002, readoutColourId = 0x20660003, pointerColourId = 0x20660004 };
    static juce::Colour ink (const juce::Component& c) { return c.findColour (inkColourId, true); }     // lettering
    static juce::Colour paper (const juce::Component& c) { return c.findColour (paperColourId, true); } // lettering on a box of ink
    static juce::Colour readout (const juce::Component& c) { return c.findColour (readoutColourId, true); }

    // A fader's lit cap; its slot is cut in the panel's face. The slider's bounds are its travel plus room for the cap.
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float position, float min, float max,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider& s) override { return faderCapRoom (capAlong (s)); }
    static int faderCapRoom (float along) { return juce::roundToInt (along * 0.5f) + 3; }
    static Body bodyIn (const juce::Slider& s) { return (Body) (int) s.getProperties().getWithDefault (bodyProperty, 0); }
    static float capAlong (const juce::Slider& s)
    {
        return bodyIn (s) == Body::slim ? size::slimFaderCapAlong : bodyIn (s) == Body::chrome ? size::chromeFaderCapAlong : bodyIn (s) == Body::block ? size::blockFaderCapAlong : size::faderCapAlong;
    }
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider&) override;

    // What is printed round a knob: nothing (but the middle mark of one that goes both ways), eleven
    // marks, those with fine marks between, or the marks inside a circle. Automatic: fine round a big
    // knob, nothing round a small one. Kept in the slider's property of this name.
    enum class Scale { automatic, none, marks, fine, ring };
    static inline const juce::Identifier scaleProperty { "omegaScale" };

    // How a knob is built. Automatic: by its size, the big fluted one or the small plain one. Skirted: the
    // SDS-3's tall black knob on a wide thin skirt, no scale. Facet: a black knob sloped where it points. Bar: a selector with
    // a bar across it. Those two with Red: a red block where they point; silver and silverBar: in silver. Ringed: a small flat black knob with a bright edge and a white line; endless: the same with no line, for
    // one that stands for a wheel. Slim: an upright fader with a narrow black lever for its cap; chrome: with a wide metal bar. Kept in
    // the slider's property of this name.
    // A ringed knob, its foot this wide; angle: where its line points, or none.
    static void drawDrumKnob (juce::Graphics&, juce::Point<float> centre, float radius, std::optional<float> angle, juce::Colour mark, bool black); // tall, with a short mark at its cap's edge
    static void drawRingedKnob (juce::Graphics&, juce::Point<float> centre, float footRadius, std::optional<float> angle, juce::Colour line);

    // A knob with a flat coloured cap, its foot this wide.
    static void drawCappedKnob (juce::Graphics&, juce::Point<float> centre, float footRadius, float angle, juce::Colour cap, juce::Colour line, bool clear = false); // clear: plastic lit in that colour

    // The shadow of a knob drawRotarySlider draws `outer` from its centre to the ends of its ticks.
    static void drawKnobShadow (juce::Graphics&, juce::Point<float> centre, float outer, const juce::Slider&);

    // The black panel between its walnut cheeks (cheek wide each side), filling width x height from
    // the top left. Every Omega panel and plate, at any height.
    // A dark metal rail with a screw at each end, any size: the top bar, and what divides the rack's slots.
    static void drawRail (juce::Graphics&, juce::Rectangle<float>);
    static void drawPanelBackdrop (juce::Graphics& g, int width, int height, int cheek, bool withScrews = true);
    // The same with a photographed face (art::face) in place of the plain black one; its screws are in the picture.
    static void drawPanelFace (juce::Graphics& g, const art::Face& face, int width, int height, int cheek);
    // The title, its rule and two subtitle lines from titleTopLeft, and the mark centred on markX
    // (its box from markY - 8, 46 high).
    static void drawPanelTitle (juce::Graphics& g, const juce::String& title, const juce::String& subTop,
                                const juce::String& subBottom, juce::Point<int> titleTopLeft, int markX, int markY,
                                juce::Colour ink = colour::text);
};
} // namespace omega::ui
