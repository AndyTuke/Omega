#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace omega::minipops7::print
{
// The panel's places are measured on the owner's picture of the original, 2507 pixels wide, its case from 45 to 1365 down.
// Ours is wider for its height, as every instrument in the rack is one size: places spread out, parts keep their shape.
// tools/panel-art/render.py (MP_X, MP_Y) places the face's own parts the same way.
inline constexpr float partScale = 640.0f / 1320.0f;
constexpr float x (float picture) { return 22.0f + picture * 1456.0f / 2507.0f; } // between the rack's boards
constexpr float y (float picture) { return (picture - 45.0f) * partScale; }
inline juce::Point<float> at (float px, float py) { return { x (px), y (py) }; }
inline juce::Point<int> spot (float px, float py) { return at (px, py).roundToInt(); }
inline juce::Rectangle<float> box (float left, float top, float right, float bottom)
{
    return juce::Rectangle<float>::leftTopRightBottom (x (left), y (top), x (right), y (bottom));
}

inline const juce::Colour ink { 0xff11110e }, paper { 0xffcdc7a2 }, orange { 0xffc2431e };

// The original's step n key and what is printed in line with it.
inline constexpr float firstKey = 463.0f, keyPitch = 112.9f;
constexpr float keyX (int key) { return firstKey + keyPitch * (float) key; }

// Everything printed on the case but the green blocks. title: the name in its frame; lip: letters pressed into the
// front edge, spread along it.
void paint (juce::Graphics&, const juce::String& title, const juce::String& lip);
// The black boxes under the step numbers; page: the bar of a long pattern the keys show, or -1.
void paintBarWord (juce::Graphics&, int key, bool chosen);
juce::Rectangle<float> barBox (int key);
} // namespace omega::minipops7::print
