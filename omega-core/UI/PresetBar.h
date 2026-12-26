#pragma once

#include "UI/PanelControls.h"

#include <Persistence/PresetManager.h>

namespace omega::ui
{
// The preset selector along the top of a panel: previous and next arrows, the current preset's
// name (click it for the list, Init, save as, delete and the folder), and SAVE.
class PresetBar : public juce::Component, private juce::Timer
{
public:
    PresetBar (PresetManager&, StatusBar&);

    void askToSave(); // as its SAVE button does

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); hover = -1; repaint(); }

private:
    enum Part { previous, name, next, save, numParts };

    void timerCallback() override;   // the name can change from the host (a project load)
    int partAt (juce::Point<int>) const;
    void showMenu();
    void askNameAndSave (const juce::String& suggestion);
    void saveChecked (const juce::String& name);
    void confirmDelete();

    PresetManager& presets;
    StatusBar& status;
    std::array<juce::Rectangle<int>, numParts> areas;
    juce::String shownName;
    int hover = -1;
};
} // namespace omega::ui
