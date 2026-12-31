#pragma once

#include "UI/StepKeyPanel.h"

#include <array>
#include <initializer_list>

namespace omega::ui
{
// The case Behringer's small drum machines share: the same knobs, headings, sockets and keys in the same places, in other
// colours. Places are measured on the owner's picture of the Mini Pops 7, 2507 pixels wide, its case from 45 to 1365 down;
// other machines' pictures come to the same once scaled. Ours is wider for its height, as every instrument in the rack is
// one size: places spread out, parts keep their shape. tools/panel-art/render.py (MP_X, MP_Y) places the faces' own parts so.
struct StepBoxPrinter : PanelPrinter
{
    static constexpr PictureMap picture { 0.0f, 45.0f, 1456.0f / 2507.0f, 640.0f / 1320.0f };
    static constexpr float firstKey = 463.0f, keyPitch = 112.9f, knobRow = 334.0f, bigRow = 618.0f, lampRow = 1012.0f, keyRow = 1096.0f;
    static constexpr std::array<float, 9> knobs { 156.0f, 355.0f, 555.0f, 754.0f, 954.0f, 1153.0f, 1951.0f, 2152.0f, 2350.0f };
    static constexpr float x (float px) { return picture.x (px); }
    static constexpr float y (float py) { return picture.y (py); }
    static juce::Point<float> at (float px, float py) { return picture.at (px, py); }
    static juce::Rectangle<float> box (float l, float t, float r, float b) { return picture.box (l, t, r, b); }
    static constexpr float keyX (int key) { return firstKey + keyPitch * (float) key; }
    static constexpr float socketX (int socket) { return 1311.0f + 120.8f * (float) socket; }
    static juce::Rectangle<float> barBox (int key) { return box (keyX (key) - 32.0f, 1228.0f, keyX (key) + 32.0f, 1260.0f); }

    // paper: lettering on blocks of colour. small: the words over the step keys. chosen: the bar the keys show.
    struct Colours { juce::Colour ink, paper, small, chosen; };
    enum class Marks { small, big, dots };

    StepBoxPrinter (juce::Graphics& graphics, const Colours& colours) : PanelPrinter (graphics, picture, colours.ink), c (colours) {}

    void marks (float px, float py, Marks) const;          // round a knob
    void sockets (std::initializer_list<const char*>) const; // an arrow in or out over each, its name under it
    void headings (const char* second) const;              // the row of names over the big knobs; the second differs
    void mode() const;                                     // MODE: four places, two for whole songs and two for one pattern
    void name() const;                                     // "omega"
    void groove() const;                                   // across the case
    void nameAndGroove() const { name(); groove(); }
    void keyArea() const;                                  // all of the lower half but the bars' words
    void barWord (int key, bool chosen) const;
    void lip (const juce::String& words, juce::Colour letter) const; // pressed into the front edge, spread along it
    void boxed (const juce::String&, float px, float py, float w, float h, float capitals) const;

    const Colours c;

private:
    void notes() const;
};

// Its controls. A product adds its own switches and what is written round its INSTRUMENT knob.
class StepBoxPanel : public StepKeyPanel
{
protected:
    using StepKeyPanel::StepKeyPanel;
    static constexpr PictureMap picture = StepBoxPrinter::picture;

    static Layout keysLayout (juce::Colour stepKeys, juce::Colour otherKeys, void (*paintBarWord) (juce::Graphics&, int key, bool chosen));
    void addKnobs (std::initializer_list<const char*> small); // left to right; then TEMPO, VOLUME and the power light
    PanelKnob& addInstrumentKnob (float fromDegrees, float toDegrees);
    void addModeKnob();
    void addSockets (const PatchBay&, const char* in, std::array<const char*, 4> outs);
    bool isWriting() const override { return choiceOf ("mode") == 1; }

private:
    static constexpr float firstKey = StepBoxPrinter::firstKey, keyPitch = StepBoxPrinter::keyPitch, lampRow = StepBoxPrinter::lampRow, keyRow = StepBoxPrinter::keyRow;
    static constexpr float socketX (int i) { return StepBoxPrinter::socketX (i); }
    static juce::Rectangle<float> barBox (int key) { return StepBoxPrinter::barBox (key); }
    PanelKnob& place (const char* id, float px, float py, bool big);
};
} // namespace omega::ui
