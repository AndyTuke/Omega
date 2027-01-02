#pragma once

#include <juce_graphics/juce_graphics.h>

namespace omega::ui
{
// Every colour and size the Omega panels draw with. Drawing code uses these names, never literals,
// so a restyle is one edit (docs/design-ui-family.md).
namespace colour
{
inline const juce::Colour window      { 0xff0b0b0c };
inline const juce::Colour panelLit    { 0xff333337 }; // the black paint nearest the lamp, up and left
inline const juce::Colour panelFace   { 0xff252528 }; // ... across the middle
inline const juce::Colour panelShade  { 0xff19191c }; // ... and furthest away
inline const juce::Colour text        { 0xffecece8 };
inline const juce::Colour textDim     { 0xff9a9ca2 };
inline const juce::Colour knobRim     { 0xff3c3d42 };
inline const juce::Colour pointer     { 0xfff4f4f0 };
inline const juce::Colour accent      { 0xffe8a33d };  // amber: lit switches
inline const juce::Colour playHead    { 0xff5fdc8a };  // green
inline const juce::Colour writeHead   { 0xffe5534b };  // red
inline const juce::Colour ledOff      { 0xff34353a };
inline const juce::Colour windowOff   { 0xffb6b7bd }; // a small flat lamp's window, not lit
inline const juce::Colour keyWindowOff { 0xff8b8c8e }; // ... in a key
inline const juce::Colour digitLit     { 0xffff3a30 }; // a bar of a number display
inline const juce::Colour digitUnlit   { 0xff35292a };
inline const juce::Colour bitOff      { 0xff8c8080 }; // a clear lens, not lit
inline const juce::Colour bitOn       { 0xffff3026 };
inline const juce::Colour buttonCyan  { 0xff35b8e8 };
inline const juce::Colour buttonOrange{ 0xffff6a2a };
inline const juce::Colour buttonTeal  { 0xff2fc4a8 };
inline const juce::Colour padRed      { 0xffe03030 };
inline const juce::Colour padGrey     { 0xffa4a4a3 };
inline const juce::Colour padBlack    { 0xff1c1c1e };
inline const juce::Colour keyGrey     { 0xffb9bab4 }; // the grey rubber keys
inline const juce::Colour frameGrey   { 0xffb0b1bc }; // a framed key's frame, not lit
inline const juce::Colour keyWell     { 0xff060708 }; // the hole such a key stands in, where it has one
inline const juce::Colour frameInk    { 0xffd2d4da }; // ... and what is printed on the key
inline const juce::Colour keyInk      { 0xff26282a }; // ... and what is printed on them
inline const juce::Colour faderLight  { 0xffdfe9ff }; // the light in a fader's cap
inline const juce::Colour caseLip     { 0xff232326 }; // the case's edge above and below the panel

// A new cable is red; each cable's colour can be changed from its menu.
inline const juce::Colour cableDefault { 0xffb83a30 };

// Chrome around the panels: bar buttons (the preset bar, the rack's bars) and the rack's rails.
inline const juce::Colour barButton      { 0xff17181a };
inline const juce::Colour barButtonHover { 0xff2c2d31 };
inline const juce::Colour menuBack       { 0xff1c1c1f };
inline const juce::Colour menuHighlight  { 0xff3a3b41 };
inline const juce::Colour railTop        { 0xff2a2b2f };
inline const juce::Colour railBottom     { 0xff17181a };
inline const juce::Colour railEdge       { 0xff3c3d42 };

// Omega Rack's mixer buttons, lit.
inline const juce::Colour muteLit { 0xffe5534b };
inline const juce::Colour soloLit { 0xffe8a33d };
inline const juce::Colour ownOutLit { 0xff4fb3c8 }; // a rack channel on its own output

// A level meter's lights: up to -12 dB, up to -3 dB, and above.
inline const juce::Colour meterLow { 0xff5fdc8a };
inline const juce::Colour meterMid { 0xffe8a33d };
inline const juce::Colour meterHigh { 0xffe5534b };
} // namespace colour

namespace size
{
inline constexpr float labelFont = 11.5f;
inline constexpr float frameFont = 10.4f; // ... on a framed one
inline constexpr float keyFont = 10.2f;  // a name printed on a key
inline constexpr float titleFont = 13.0f;
inline constexpr float transportIcon = 10.0f; // the play triangle and stop square on a bar button
inline constexpr int numberDragStep = 4;       // a number box moves one step per this many pixels
inline constexpr int labelHeight = 15;
inline constexpr int statusHeight = 26;

// One instrument panel, in reference pixels: every instrument editor and the rack's slots agree on
// these (docs/design-plugin-family.md, "Panel geometry").
inline constexpr int panelWidth = 1500;
inline constexpr int panelHeight = 640;   // the panel itself, what a window showing it inside shows
inline constexpr int editorHeight = 668;  // the panel and its status strip, the editor's own window
inline constexpr int cheek = 22;          // each walnut end
inline constexpr int statusTop = panelHeight + 2;

// The bar above the panel, the same in every window (TopBar).
inline constexpr int topBarHeight = 40;
inline constexpr int windowHeight = topBarHeight + editorHeight; // a device's own window
inline constexpr int presetBarX = 600, presetBarWidth = 340, presetBarHeight = 26;
inline constexpr int outputsX = 400, outputsWidth = 170;
inline constexpr int versionLeft = 1200;

// Panel printing and furniture (docs/design-ui-family.md, "Panel title", "Screws").
inline constexpr float panelTitleFont = 24.0f;
inline constexpr float panelSubtitleFont = 11.0f;
inline constexpr float markFont = 40.0f;      // the "omega" maker's mark
inline constexpr float versionFont = 10.5f;   // the build text, on the top bar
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

// The panel's surface: how far the walnut ends shade it, and one pixel of the paint texture.
inline constexpr float woodShadowLeft = 16.0f;
inline constexpr float woodShadowRight = 6.0f;
inline constexpr float paintTexturePixel = 0.5f;
inline constexpr float caseLip = 5.0f;

// The scales printed round knobs: line widths.
inline constexpr float scaleMark = 1.7f;
inline constexpr float scaleFine = 1.1f;

// A fader: its cap along the travel (as modelled in tools/panel-art), and how far its light reaches.
inline constexpr float faderGlow = 22.0f;
inline constexpr float faderCapAlong = 15.0f;
inline constexpr float slimFaderCapAlong = 21.0f;
inline constexpr int slimFaderWidth = 26;
inline constexpr float blockFaderCapAlong = 28.0f;
inline constexpr int blockFaderWidth = 44;
inline constexpr float chromeFaderCapAlong = 13.0f;
inline constexpr int chromeFaderWidth = 44;
inline constexpr int faderWidth = 44;            // its bounds across the travel

// The slot of a fader on a panel without a picture of its own, and how far it goes on past the travel; and a level meter
// (docs/design-ui-family.md, "Fader slot", "Level meter").
inline constexpr float faderSlotWidth = 5.0f, faderSlotOver = 6.0f;
inline constexpr float meterBar = 7.0f, meterBarWide = 17.0f;
inline constexpr int meterWindow = 20, meterWindowWide = 44;
inline constexpr float meterLight = 4.5f, meterLightGap = 1.5f;

// The parts' sizes on the panel (docs/design-ui-family.md, "Photographic parts").
inline constexpr float jackNutRadius = 15.5f;    // centre to a corner
inline constexpr float switchNutRadius = 13.0f;
inline constexpr float switchPitch = 20.0f;      // centre to bat tip, and the spacing of the position names
inline constexpr int switchLegendGap = 22;        // switch centre to the near edge of a position name
inline constexpr float switchLegendFont = 9.5f;

// Cable plugs, seen from above, and how a stack of them on one jack fans out (design doc, "Patch cables").
inline constexpr float plugRadius = 10.0f;      // the metal collar
inline constexpr float cableWidth = 6.5f;       // a patch cable's body
inline constexpr float cableShadowDx = 2.5f;    // its shadow on the panel, the light being up and left
inline constexpr float cableShadowDy = 5.0f;
inline constexpr float cableShadowSpread = 7.0f; // the shadow's soft edge, this much wider than the cable
inline constexpr float cableBootLength = 13.0f; // the thicker sleeve where a lead leaves its plug
inline constexpr float cableBootWidth = 2.5f;   // ... this much wider than the cable
inline constexpr float plugStackDx = 3.0f;
inline constexpr float plugStackDy = 4.0f;
inline constexpr int plugStackMaxSteps = 3;
} // namespace size

// How long things take (docs/rack/design-ui.md).
namespace timing
{
inline constexpr int wheelLatchMs = 300;  // after a wheel scroll, controls pass the wheel on this long
inline constexpr int dragUnfoldMs = 600;  // a dragged cable resting this long on a folded rail unfolds it
inline constexpr int meterHoldMs = 1500;     // a meter's highest light stays this long
inline constexpr float meterFallDb = 24.0f;  // and it falls this far a second
inline constexpr int ceilingLampMs = 300;    // the ceiling's lamp stays lit after the last peak it held
} // namespace timing

// How strongly an effect is drawn (an alpha).
namespace strength
{
inline constexpr float panelEdgeLit = 0.22f;   // the panel's top edge, catching the light
inline constexpr float panelEdgeShade = 0.6f;  // its bottom edge
inline constexpr float woodShadow = 0.6f;      // against the walnut

// Buttons and lights: how bright one is, against its picture, off and on, and the light it gives.
inline constexpr float unlitGain = 0.8f;
inline constexpr float litGain = 1.45f;
inline constexpr float frameGain = 0.95f;      // a framed key's frame, not lit
inline constexpr float wellLip = 0.30f;        // the well's lower edge, catching the light
inline constexpr float wellGlow = 0.85f;       // under a lit key that stands in a well of its own, at its brightest
inline constexpr float lampOff = 0.72f;       // how far an unlit lamp's colour goes to grey
inline constexpr float litCore = 0.6f;
inline constexpr float meterUnlit = 0.16f;     // a meter's light that is off, behind its glass
inline constexpr float emptyStrip = 0.35f;     // a mixer strip with nothing on it, or a choice that does nothing now
inline constexpr float glow = 0.42f;

// Patch cables (design doc, "Patch cables"): alphas, and how a cable's own colour is shaded round it.
inline constexpr float cableShadow = 0.13f;     // each of the shadow's layers
inline constexpr float cableGhost = 0.7f;       // a cable being moved (a fresh one while dragged)
inline constexpr float cableEdgeShade = 1.3f;   // darker(), the side turned away from the light
inline constexpr float cableLift = 0.35f;       // brighter(), the side facing it
inline constexpr float cableShine = 0.5f;       // the thin white shine along it
inline constexpr float cableBootShade = 0.35f;  // darker(), the sleeve at the plug
} // namespace strength

// Printed text on the panel: a condensed sans where the system has one (Windows 11 does), else the default.
inline juce::Font panelFont (float height, bool bold = true)
{
    // Drawn narrow and a little taller. (Its own condensed cut comes out with the wide cut's spacing.)
    return juce::Font (juce::FontOptions ("Bahnschrift", height * 1.12f, bold ? juce::Font::bold : juce::Font::plain).withHorizontalScale (0.80f));
}

// The maker's mark: plain lowercase "omega", not the original maker's logo.
inline juce::Font markFont()
{
    return juce::Font (juce::FontOptions ("Segoe UI", size::markFont, juce::Font::plain));
}
} // namespace omega::ui
