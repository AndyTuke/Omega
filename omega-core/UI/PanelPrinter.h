#pragma once

#include "UI/Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace omega::ui
{
// Places measured on a picture of the original, turned into the panel's own pixels. Every panel in the rack is one size, so
// places spread out across it (scaleX) while parts and lettering keep their shape (scaleY).
struct PictureMap
{
    float left, top;      // the picture's pixel at the panel's top left corner, between the walnut ends
    float scaleX, scaleY;

    constexpr float x (float px) const { return (float) size::cheek + (px - left) * scaleX; }
    constexpr float y (float py) const { return (py - top) * scaleY; }
    juce::Point<float> at (float px, float py) const { return { x (px), y (py) }; }
    juce::Point<int> spot (float px, float py) const { return at (px, py).roundToInt(); }
    juce::Rectangle<float> box (float l, float t, float r, float b) const
    {
        return juce::Rectangle<float>::leftTopRightBottom (x (l), y (t), x (r), y (b));
    }
};

enum class Face { wide, wideThin, square, narrow, narrowThin, narrowBold, medium, heavy, name, humanist, serif, serifUpright, serifBold };

// Prints lettering and lines on a panel, everything placed and sized in the picture's pixels.
struct PanelPrinter
{
    juce::Graphics& g;
    PictureMap map;
    juce::Colour ink;

    PanelPrinter (juce::Graphics& graphics, const PictureMap& m, juce::Colour c) : g (graphics), map (m), ink (c) {}

    juce::Font fontOf (Face, float capitals) const; // at the size that makes its capitals so many picture pixels high
    juce::GlyphArrangement lineOf (const juce::String&, float capitals, Face) const;

    // Middle of the text at px, py; align -1 ends there, +1 starts there.
    void say (const juce::String&, float px, float py, float capitals, Face, juce::Colour, int align = 0) const;
    void say (const juce::String& text, float px, float py, float capitals, Face face = Face::wide) const { say (text, px, py, capitals, face, ink); }

    // Squared lettering with round corners, as drum machines' names have, filling the box.
    void squared (const juce::String&, float l, float t, float r, float b, juce::Colour) const;

    void mark (float px, float py) const; // "omega", where the original has its maker's logo

    void frame (float l, float t, float r, float b, float corner, juce::Colour, float thick) const;
    void frame (float l, float t, float r, float b, float corner = 4.0f) const { frame (l, t, r, b, corner, ink, 1.4f); }
    void solid (float l, float t, float r, float b, float corner, juce::Colour) const;
    void solid (float l, float t, float r, float b, float corner = 3.0f) const { solid (l, t, r, b, corner, ink); }
    void line (std::initializer_list<juce::Point<float>>, juce::Colour, float thick = 1.3f) const;
    void line (std::initializer_list<juce::Point<float>> points) const { line (points, ink, 1.3f); }
    void dot (juce::Point<float> panelPlace, float radius, juce::Colour) const;
    void dot (juce::Point<float> panelPlace, float radius) const { dot (panelPlace, radius, ink); }

    // The slot a slide switch's or a fader's cap runs in, cut into the panel; in the panel's own pixels.
    // Extra heavy lettering in the panel's own pixels, in the colour set: for what is printed on keys.
    static void heavy (juce::Graphics&, const juce::String&, juce::Point<float> centre, float capitals);
    static void thicken (juce::Graphics&, const juce::GlyphArrangement&, float capitals);
    static void slot (juce::Graphics&, juce::Point<float> centre, float along, float wide, bool across);
    // Marks round a knob, from one angle to another in degrees clockwise from the top; the radii in the panel's own pixels.
    void marks (juce::Point<float> centre, float from, float to, int count, float inner, float outer, float thick) const;

    // A heading with a line running out from it each way, from l to r. drop: the line turns down (or up, if negative) that
    // far at its ends, round a corner, as a bracket over or under what it names.
    void heading (const juce::String&, float px, float py, float l, float r, float capitals, Face, float thick, float drop = 0.0f) const;
};
} // namespace omega::ui
