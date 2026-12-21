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
inline const juce::Colour cableDefault { 0xffd8352a };
} // namespace colour

namespace size
{
inline constexpr float labelFont = 11.5f;
inline constexpr float titleFont = 13.0f;
inline constexpr int labelHeight = 15;
inline constexpr int statusHeight = 26;
} // namespace size

// Printed text on the panel: a condensed sans where the system has one (Windows 11 does), else the default.
inline juce::Font panelFont (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions ("Bahnschrift", height, bold ? juce::Font::bold : juce::Font::plain));
}
} // namespace omega::ui
