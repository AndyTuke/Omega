#pragma once

#include "Audio/BoomChickParams.h"

#include <UI/PanelEditor.h>

#include <vector>

namespace omega::boomchick
{
class BoomChickProcessor;

// The Boom Chick's front panel. The sixteen numbered keys are the chosen drum's steps, until EDIT and another key give them something
// else to do (a screen, in the original's words); what is lit then says how much. EDIT stays down here until the next press,
// and a right-click on a key does the same in one go. A step is held by a right-click, for VALUE to move.
class BoomChickEditor : public omega::ui::PanelEditor
{
public:
    explicit BoomChickEditor (BoomChickProcessor&);

private:
    enum class Screen { steps, human, swing, quantize, wave1, wave2, openHat, makeBeat, euclidean, load, save, song, songParts, copy, clear, length, division, channel, rolls, chances };
    enum UpperKey { edit = 0, firstDrum = 1, stepMode = 7, live, roll, seq, clear, page, stop, play, record };

    void addKnobs();
    void addLamps();
    void addKeys();
    void addSockets();
    void refresh();

    void pressUpper (int key, bool secondary);
    void pressDrum (int drum, bool secondary);
    void pressStep (int key, bool secondary);
    void pressStepAfterEdit (int key);
    void show (Screen); // or, when it is there already, the steps again
    void turnValue (int by);

    // What a screen that sets one number shows and sets. On the keys, 1 is the first; 0 lights none.
    struct Range { int least, most; };
    std::optional<Range> range() const; // none: the screen is not of that kind
    int valueNow() const;
    void setValue (int);

    void makeBeat (int fullness);
    void makeEuclid (int hits);
    void extend();
    void tap();
    void turnHeld (int by);

    juce::String upperHint (int key) const;
    juce::String stepHint (int key) const;
    juce::String valueHint() const;
    std::uint32_t stepLights() const;
    juce::Colour restOf (int upperKey) const;

    int track() const;
    int pageNow() const;
    int firstStep() const { return pageNow() * stepsPerPage; }
    void toggle (const juce::String& id) { setChoice (id, 1 - choiceOf (id)); }

    BoomChickProcessor& synth;
    std::array<omega::ui::LedButton*, 16> upperKeys {}, stepKeys {};
    std::array<juce::uint32, numTracks> struckAt {};
    std::array<juce::Colour, 16> rests {};
    omega::ui::EndlessKnob* value = nullptr;
    omega::ui::PanelKnob* tempoKnob = nullptr;

    Screen screen = Screen::steps;
    bool editArmed = false;
    int held = -1;            // the step VALUE is for
    int copyDrum = -1, copyStep = -1;
    int beatShown = 0, hitsShown = 0; // the last ones made
    std::uint32_t seed = 1;
    std::vector<juce::uint32> taps;
    float valueAngle = 0.0f;
};
} // namespace omega::boomchick
