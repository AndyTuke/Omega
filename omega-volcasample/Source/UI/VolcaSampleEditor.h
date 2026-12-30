#pragma once

#include "Audio/VolcaSampleParams.h"

#include <UI/TouchKeyEditor.h>

namespace omega::volcasample
{
class VolcaSampleProcessor;

// The Volca Sample's front panel. The grey field's knobs are the chosen part's: every part has a set of its own, and one set is
// there at a time.
class VolcaSampleEditor : public omega::ui::TouchKeyEditor, public juce::FileDragAndDropTarget
{
public:
    explicit VolcaSampleEditor (VolcaSampleProcessor&);

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct RightClick : juce::MouseListener
    {
        std::function<void()> act;
        void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) act(); }
    };

    void addKnobs();
    void addButtons();
    void addKeys();
    void addDisplay();
    void turnSongPlace (int steps);

    void pressWithFunc (int key) override;
    void pressUsual (int key, bool secondary) override;
    void loadOrSave (int key, bool saves) override;
    std::uint32_t usualLights() const override;
    std::uint32_t partsHeard() const override;
    std::uint32_t memoryLight() const override;
    juce::String usualHint (int key) const override;
    juce::String funcHint (int key) const override;
    juce::String memoryHint (int key) const override;
    juce::String memoryNow() const override;
    juce::String usualWord() const override;
    bool hasPages() const override { return songNow() < 0; }
    int numParts() const override { return volcasample::numParts; }
    juce::String muteId (int part) const override;
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    int songNow() const; // -1: none
    int sampleOf (int part) const;
    void showSampleMenu();
    void chooseFile (int place);
    void loadFile (int place, const juce::File&);

    VolcaSampleProcessor& synth;
    std::array<omega::ui::PanelKnob*, volcasample::numParts> sampleKnobs {};
    omega::ui::EndlessKnob* placeKnob = nullptr; // SAMPLE for a held place of a song
    std::unique_ptr<juce::FileChooser> chooser;
    RightClick sampleClick;
};
} // namespace omega::volcasample
