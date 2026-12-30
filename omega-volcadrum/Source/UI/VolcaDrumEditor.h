#pragma once

#include "Audio/VolcaDrumParams.h"
#include "UI/VolcaDrumScreen.h"

#include <UI/TouchKeyEditor.h>

namespace omega::volcadrum
{
class VolcaDrumProcessor;

// The Volca Drum's front panel. The knobs are the chosen part's, and of the layer shown, or of both. While the keys are steps, LEVEL and
// SELECT are VALUE and PARAM: they set the part's six other settings.
class VolcaDrumEditor : public omega::ui::TouchKeyEditor
{
public:
    explicit VolcaDrumEditor (VolcaDrumProcessor&);

private:
    enum OwnJob { activeJob = firstOwnJob, loadKitJob, saveKitJob, copyJob, chokeJob };
    enum Mark { hits, cuts, stresses }; // what the steps' keys write
    enum Param { bitParam, foldParam, driveParam, panParam, gainParam, semitoneParam, numParams };

    void addKnobs();
    void addButtons();
    void addKeys();
    void addScreen();
    void showSettingsMenu();

    void pressUsual (int key, bool secondary) override;
    void pressWithFunc (int key) override;
    void pressOwnJob (int key, bool secondary) override;
    void loadOrSave (int key, bool saves) override;
    std::uint32_t usualLights() const override;
    std::uint32_t ownJobLights() const override;
    juce::String usualHint (int key) const override;
    juce::String funcHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    juce::String memoryHint (int key) const override;
    juce::String usualWord() const override;
    int numParts() const override { return volcadrum::numParts; }
    juce::String muteId (int part) const override;
    std::uint32_t partsHeard() const override { return flashing; }
    juce::String moveText (int lane, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    void showOwn() override;

    int layerNow() const { return layerOf (part(), choiceOf ("layer") == 1 ? 1 : 0); }
    bool isBoth() const { return choiceOf ("layer") == 2; }
    juce::String paramId (int which) const;
    int laneOfMark() const { return mark == cuts ? (int) slices : mark == stresses ? (int) stress : (int) chance; }
    juce::String markText (float share) const;
    void turnMark (int by);          // the held step's chance, slices or accent
    void turnSelect (int by);
    void setSound (int);             // of the layer shown, or both
    void takeAlong();                // what is turned with both layers shown, for the second one
    void clearMotion (int whichPart); // -1: every part's, and the resonator's
    void clearSteps (int whichPart);
    void randomizeLayer();
    void randomizePattern();
    bool hasMotion (int whichPart) const;
    std::uint32_t lowerLights() const;

    VolcaDrumProcessor& synth;
    VolcaDrumScreen* screen = nullptr;
    std::array<omega::ui::PanelKnob*, numLayers> levels {};
    std::array<std::array<omega::ui::PanelKnob*, numParams>, volcadrum::numParts> values {};
    omega::ui::EndlessKnob* markKnob = nullptr;
    omega::ui::PanelKnob* tempoLight = nullptr;
    omega::ui::LedButton *editKey = nullptr, *activeKey = nullptr, *layerKey = nullptr, *jumpKey = nullptr, *muteButton = nullptr, *playButton = nullptr, *recordButton = nullptr;
    int mark = hits, param = bitParam;
    std::array<float, numLayerKnobs + 2> seen {}; // the first layer's knobs, LEVEL and its sound, when last looked at
    int seenFor = -1, heldSeen = -1;
    std::array<std::uint8_t, numLayerKnobs> movesSeen {};
    std::array<int, volcadrum::numParts> flashFor {};
    std::uint32_t flashing = 0;
    juce::Random dice;
};
} // namespace omega::volcadrum
