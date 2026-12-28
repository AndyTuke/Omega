#pragma once

#include "UI/RackControls.h"

#include <UI/LevelMeter.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace omega::rack
{
// The mixer page (docs/rack/design-ui.md, "The mixer page"): a strip for each channel with its sends, one for each effect's
// return, the master, and the three effects along the foot. Its faders and meters take whatever height the window has to
// spare.
class RackMixerPage : public juce::Component, private juce::Timer
{
public:
    RackMixerPage (RackProcessor&, omega::ui::StatusBar&);

    static constexpr int leastHeight = 888, mostExtra = 240;
    void setRoom (int height);      // the height there is to fill
    void setRunning (bool);         // the meters move only while the page shows
    void refresh();                 // what is in the slots, or in the OUT jacks, changed
    juce::StringArray overlaps() const; // controls that lie over each other, for the tests

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Strip // a channel, or a return
    {
        juce::String name;
        int x = 0;
        bool empty = false;
        std::vector<juce::Component*> controls;
    };
    struct InsertBlock // the effect in a channel, or one of the master's two
    {
        int number = 0, x = 0, type = 0;
        Strip* strip = nullptr;
        std::unique_ptr<omega::ui::BarButton> choose;
        std::array<omega::ui::PanelKnob*, omega::InsertEffect::numKnobs> knobs {};
        omega::ui::LedButton* on = nullptr;
    };
    enum Feel { straight, dotted, triplet };
    static constexpr int numTimes = 7; // free, then the notes from 1/32 to 1/1

    void timerCallback() override;
    void addFader (Strip&, const juce::String& id, int x);
    void addMeter (Strip*, const juce::String& name, omega::PeakHold&, int x, bool wide);
    void addSet (std::vector<omega::ui::LedButton*>&, const juce::StringArray& labels, std::vector<int> places, int width,
                 std::function<int()> current, std::function<void (int)> pick, std::function<juce::String (int)> hint);
    void addEffects();
    void addInsert (int number, int x, Strip*);
    void showInsert (InsertBlock&, int type);
    void chooseInsert (InsertBlock&);
    void pickInsert (InsertBlock&, int type);
    void showModulationType (int);
    void pickModulationType (int);
    void pickReverbType (int);
    static std::array<std::pair<const char*, float>, 7> reverbStart (int type);
    int delayTime() const;  // which of the row is lit
    Feel delayFeel() const; // of the division, even while the time is free
    void pickDelayTime (int);
    void pickDelayFeel (Feel);
    void showDelay();
    juce::String delayText() const;
    void paintScale (juce::Graphics&, int tickLeft, int numbersRight, float strength) const;
    int yOf (float dB) const; // on the faders' and the meters' scale

    void placeLater (std::function<void()> f) { placers.push_back (std::move (f)); } // done again at every new height
    void placeKnob (const juce::String& id, int x, int y, int diameter, Strip*);

    RackProcessor& rack;
    omega::ui::StatusBar& status;
    RackControls controls { *this, rack, status };
    const int ownOutRow; // the height the OWN OUT buttons take
    const bool hasTempo; // or the delay is always in milliseconds
    int extra = 0;
    std::vector<std::function<void()>> placers;

    std::array<Strip, numSlots> channels;
    std::array<Strip, RackReturns::numReturns> returnStrips;
    std::vector<std::unique_ptr<omega::ui::LevelMeter>> meters;
    std::vector<std::unique_ptr<InsertBlock>> inserts;
    omega::ui::IndicatorLight ceilingLamp;
    juce::uint32 lampUntil = 0;
    bool lampLit = false;
    juce::uint32 lastTick = 0;

    struct ModulationKnob { juce::String id, label; omega::ui::PanelKnob* knob; int place; };
    std::vector<ModulationKnob> modulationKnobs;
    std::vector<omega::ui::PanelKnob*> reverbKnobs;
    std::vector<omega::ui::LedButton*> modulationTypes, delayTimes, reverbTypes;
    omega::ui::LedButton* dottedButton = nullptr;
    omega::ui::LedButton* tripletButton = nullptr;
    omega::ui::PanelKnob* delayTimeKnob = nullptr;
};
} // namespace omega::rack
