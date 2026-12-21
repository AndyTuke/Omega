#pragma once

#include <juce_graphics/juce_graphics.h>

namespace omega::ui
{
// Every colour and size the Omega panels draw with. Drawing code uses these names, never literals,
// so a restyle is one edit (docs/design-ui-family.md).
namespace colour
{
inline const juce::Colour window      { 0xff17181b };
inline const juce::Colour plate       { 0xff24262b };
inline const juce::Colour plateEdge   { 0xff3a3d44 };
inline const juce::Colour text        { 0xffd9dbe0 };
inline const juce::Colour textDim     { 0xff8a8e98 };
inline const juce::Colour knobBody    { 0xff111214 };
inline const juce::Colour knobRim     { 0xff4a4d55 };
inline const juce::Colour pointer     { 0xfff2f2f2 };
inline const juce::Colour accent      { 0xffe8a33d };  // amber: lit LEDs, on bits
inline const juce::Colour playHead    { 0xff58d68d };  // green
inline const juce::Colour writeHead   { 0xffe5534b };  // red
inline const juce::Colour ledOff      { 0xff32343a };
inline const juce::Colour jackHole    { 0xff08090a };
inline const juce::Colour jackNut     { 0xff6d717b };

// Cable colours by what the source jack carries.
inline const juce::Colour cableAudio  { 0xffe8a33d };
inline const juce::Colour cableCv     { 0xff4aa3e0 };
inline const juce::Colour cableGate   { 0xffe5534b };
inline const juce::Colour cableClock  { 0xff58d68d };
} // namespace colour

namespace size
{
inline constexpr float labelFont = 11.0f;
inline constexpr float titleFont = 13.0f;
inline constexpr int labelHeight = 15;
inline constexpr int statusHeight = 26;
} // namespace size
} // namespace omega::ui
