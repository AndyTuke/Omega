#pragma once

#include <juce_graphics/juce_graphics.h>

namespace omega::ui
{
// Every colour and size the Omega panels draw with. Drawing code uses these names, never literals,
// so a restyle is one edit (docs/design-ui-family.md).
namespace colour
{
inline const juce::Colour window      { 0xff0b0b0c };
inline const juce::Colour panelTop    { 0xff1a1a1c };
inline const juce::Colour panelBottom { 0xff0d0d0e };
inline const juce::Colour woodLight   { 0xff8a5a36 };
inline const juce::Colour woodDark    { 0xff5a3820 };
inline const juce::Colour woodDeep    { 0xff3a2414 }; // the grain's dark lines and the cheek's rounded edges
inline const juce::Colour text        { 0xffecece8 };
inline const juce::Colour textDim     { 0xff9a9ca2 };
inline const juce::Colour knobBody    { 0xff0a0a0b };
inline const juce::Colour knobRim     { 0xff3c3d42 };
inline const juce::Colour pointer     { 0xfff4f4f0 };
inline const juce::Colour capLight    { 0xffe6e7ea };
inline const juce::Colour capDark     { 0xff7f8186 };
inline const juce::Colour accent      { 0xffe8a33d };  // amber: lit switches
inline const juce::Colour playHead    { 0xff5fdc8a };  // green
inline const juce::Colour writeHead   { 0xffe5534b };  // red
inline const juce::Colour ledOff      { 0xff34353a };
inline const juce::Colour bitOff      { 0xff8a6c64 };
inline const juce::Colour bitOn       { 0xffff5a1f };
inline const juce::Colour jackHole    { 0xff050506 };
inline const juce::Colour jackNut     { 0xffb4b7bd };
inline const juce::Colour jackNutDark { 0xff5d6066 };
inline const juce::Colour buttonCyan  { 0xff35b8e8 };
inline const juce::Colour buttonOrange{ 0xffff6a2a };
inline const juce::Colour buttonTeal  { 0xff2fc4a8 };
inline const juce::Colour padRed      { 0xffe03030 };
inline const juce::Colour padGrey     { 0xffb4b4b2 };

// A new cable is red; each cable's colour can be changed from its menu.
inline const juce::Colour cableDefault { 0xffb83a30 };

// Panel screws.
inline const juce::Colour screwHead { 0xff050506 };
inline const juce::Colour screwRim  { 0xff3a3b3f };
inline const juce::Colour screwSlot { 0xff1c1c1e };

// Chrome around the panels: bar buttons (the preset bar, the rack's bars) and the rack's rails.
inline const juce::Colour barButton      { 0xff17181a };
inline const juce::Colour barButtonHover { 0xff2c2d31 };
inline const juce::Colour railTop        { 0xff2a2b2f };
inline const juce::Colour railBottom     { 0xff17181a };
inline const juce::Colour railEdge       { 0xff3c3d42 };

// Omega Rack's mixer buttons, lit.
inline const juce::Colour muteLit { 0xffe5534b };
inline const juce::Colour soloLit { 0xffe8a33d };
inline const juce::Colour ownOutLit { 0xff4fb3c8 }; // a rack channel on its own output
} // namespace colour

namespace size
{
inline constexpr float labelFont = 11.5f;
inline constexpr float titleFont = 13.0f;
inline constexpr int labelHeight = 15;
inline constexpr int statusHeight = 26;

// One instrument panel, in reference pixels: every instrument editor and the rack's slots agree on
// these (docs/design-plugin-family.md, "Panel geometry").
inline constexpr int panelWidth = 1500;
inline constexpr int panelHeight = 640;   // the panel itself, what a window showing it inside shows
inline constexpr int editorHeight = 668;  // the panel and its status strip, the editor's own window
inline constexpr int cheek = 22;          // each walnut end
inline constexpr int statusTop = panelHeight + 2;

// Panel printing and furniture (docs/design-ui-family.md, "Panel title", "Screws").
inline constexpr float panelTitleFont = 24.0f;
inline constexpr float panelSubtitleFont = 11.0f;
inline constexpr float markFont = 40.0f;      // the "omega" maker's mark
inline constexpr float versionFont = 10.5f;   // the build text, top right
inline constexpr float railNumberFont = 15.0f;
inline constexpr float mixerLabelFont = 11.0f;
inline constexpr float dividerWidth = 1.2f;
inline constexpr float screwRadius = 8.0f;
inline constexpr float screwInset = 44.0f;    // from each end of the panel
inline constexpr float screwEdge = 14.0f;     // from the top and bottom edges
inline constexpr float railScrewRadius = 6.0f;
inline constexpr float railScrewInset = 30.0f;
inline constexpr float foldArrow = 1.0f;      // the fold triangle's scale: 5 / 3.5 / 4.5 pixels
inline constexpr float mixerCaptionFont = 9.5f; // the slot name under a mixer strip
inline constexpr float ropeMaxSag = 120.0f;     // the most a patch cable hangs below its ends
inline constexpr int dragScrollEdge = 48;       // a dragged cable this near the slots' edge scrolls them
inline constexpr float dragScrollSpeed = 1200.0f; // reference pixels a second, at the very edge

// Shadows a raised part casts on the panel (light from the top left).
inline constexpr float shadowDx = 2.0f;
inline constexpr float shadowDy = 3.0f;

// The toggle switch: a chrome bat on a hex nut, seen from above (docs/design-ui-family.md, "Toggle switch").
inline constexpr float switchNutRadius = 11.0f;
inline constexpr float switchBushingRadius = 7.0f;
inline constexpr float switchPitch = 20.0f;      // centre to bat tip, and the spacing of the position names
inline constexpr float switchBatBase = 2.5f;     // half-width at the bushing
inline constexpr float switchBatTip = 3.5f;      // half-width at the tip
inline constexpr float switchTipRadius = 4.5f;
inline constexpr float switchMiddleScale = 1.25f; // the tip ball, pointing at the viewer
inline constexpr int switchLegendGap = 22;        // switch centre to the near edge of a position name
inline constexpr float switchLegendFont = 9.5f;

// Cable plugs, seen from above, and how a stack of them on one jack fans out (design doc, "Patch cables").
inline constexpr float plugRadius = 10.0f;      // the metal collar
inline constexpr float plugBodyRadius = 7.0f;   // the cable's colour
inline constexpr float plugSocketRadius = 2.0f; // the socket in its back another lead can go in
inline constexpr float cableWidth = 6.0f;       // a patch cable's body
inline constexpr float cableShadowDx = 1.5f;    // its shadow on the panel, the light being up and left
inline constexpr float cableShadowDy = 3.5f;
inline constexpr float cableShadowSpread = 5.0f;   // the soft shadow, this much wider than the cable
inline constexpr float cableShadowCoreWidth = 1.0f; // the darker shadow close under it, this much wider
inline constexpr float cableShadowCoreShift = 0.6f; // ... and offset this share of the soft one (the plug's shadow too)
inline constexpr float cableEdgeWidth = 1.6f;      // the dark edge, this much wider than the body
inline constexpr float cableUndersideDx = 0.5f;    // the darker underside, turning away from the light
inline constexpr float cableUndersideDy = 1.1f;
inline constexpr float cableUndersideWidth = 0.35f; // share of the cable's width
inline constexpr float cableShineDx = -0.4f;       // the shine along its top
inline constexpr float cableShineDy = -1.1f;
inline constexpr float cableShineWidth = 0.28f;    // share of the cable's width
inline constexpr float cableBootLength = 13.0f;    // the thicker sleeve where a lead leaves its plug
inline constexpr float cableBootEdgeWidth = 4.5f;  // its dark edge, this much wider than the cable
inline constexpr float cableBootWidth = 2.5f;      // its body, this much wider than the cable
inline constexpr float plugStackDx = 3.0f;
inline constexpr float plugStackDy = 4.0f;
inline constexpr int plugStackMaxSteps = 3;
} // namespace size

// How long things take (docs/rack/design-ui.md).
namespace timing
{
inline constexpr int wheelLatchMs = 300;  // after a wheel scroll, controls pass the wheel on this long
inline constexpr int dragUnfoldMs = 600;  // a dragged cable resting this long on a folded rail unfolds it
} // namespace timing

// How strongly an effect is drawn (an alpha).
namespace strength
{
inline constexpr float dropShadow = 0.45f;
inline constexpr float nutOutline = 0.6f;
inline constexpr float panelEdge = 0.06f; // the faint white line round the black panel

// Patch cables and plugs (design doc, "Patch cables"): alphas, and how much a cable's own colour is
// darkened or brightened for its edge, underside, shine, boot and plug cap.
inline constexpr float cableShadowSoft = 0.16f;
inline constexpr float cableShadowCore = 0.30f;
inline constexpr float cableUnderside = 0.8f;
inline constexpr float cableShine = 0.45f;
inline constexpr float cableGhost = 0.7f;          // a cable being moved (a fresh one while dragged)
inline constexpr float cableEdgeShade = 0.9f;      // darker()
inline constexpr float cableUndersideShade = 0.35f; // darker()
inline constexpr float cableShineLift = 0.8f;      // brighter()
inline constexpr float cableBootShade = 0.25f;     // darker()
inline constexpr float plugShadow = 0.35f;
inline constexpr float plugCollarOutline = 0.6f;
inline constexpr float plugCollarShade = 0.4f;     // darker() of colour::capDark, the collar's far side
inline constexpr float plugCapRing = 0.55f;        // the dark ring between collar and cap
inline constexpr float plugCapHighlight = 0.22f;   // the cap's white rim
inline constexpr float plugCapLift = 0.45f;        // brighter(), the cap's lit side
inline constexpr float plugCapShade = 0.5f;        // darker(), its far side
} // namespace strength

// Printed text on the panel: a condensed sans where the system has one (Windows 11 does), else the default.
inline juce::Font panelFont (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions ("Bahnschrift", height, bold ? juce::Font::bold : juce::Font::plain));
}

// The maker's mark: plain lowercase "omega", not the original maker's logo.
inline juce::Font markFont()
{
    return juce::Font (juce::FontOptions ("Segoe UI", size::markFont, juce::Font::plain));
}
} // namespace omega::ui
