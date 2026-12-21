#pragma once

#include <UI/EditorBase.h>
#include <UI/OmegaLookAndFeel.h>
#include <UI/PanelControls.h>
#include <UI/PatchPanel.h>

#include <memory>
#include <vector>

namespace omega::labyrinth
{
class LabyrinthProcessor;

// The Labyrinth front panel: knobs, LED buttons, the two rows of sequencer lights and the patch bay,
// laid out in the original's sections at one reference size that scales as a whole. Every control is
// a parameter (or a cable parameter), so the editor only ever talks to the audio thread through the
// host's parameter system, and reads the sequencer lights from values the audio thread publishes.
class LabyrinthEditor : public omega::EditorBase
{
public:
    explicit LabyrinthEditor (LabyrinthProcessor&);
    ~LabyrinthEditor() override;

    void resized() override;

    static constexpr int referenceWidth = 1500;
    static constexpr int referenceHeight = 680;

private:
    class Content;

    void addKnob (int knob, const juce::String& label, int x, int y, int diameter);
    omega::ui::LedButton& addLed (const juce::String& label, int x, int y, juce::Colour colour, int width = 60, int led = 26);
    void addToggle (const juce::String& id, const juce::String& label, int x, int y, int width = 60);
    void addHold (const juce::String& id, const juce::String& label, int x, int y, int led = 26);
    void addPress (const juce::String& id, const juce::String& label, int x, int y);
    void addOrderButtons();
    void addScaleAndHostButtons();
    void addBufferButton (int x, int y);
    void addSequencerRows();
    void addPatchBay();
    void checkNothingOverlaps() const;

    juce::RangedAudioParameter* parameter (const juce::String& id) const;
    void setChoice (const juce::String& id, int choice);
    int choiceOf (const juce::String& id) const;
    void watch (const juce::String& id, std::function<void (float)> onChange);

    LabyrinthProcessor& processor;
    omega::ui::OmegaLookAndFeel lookAndFeel;

    std::unique_ptr<Content> content;
    omega::ui::StatusBar status;

    std::vector<std::unique_ptr<omega::ui::PanelKnob>> knobs;
    std::vector<std::unique_ptr<omega::ui::LedButton>> leds;
    std::vector<std::unique_ptr<omega::ui::ButtonPulse>> pulses;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> watchers;
    std::vector<std::unique_ptr<omega::ui::StepRow>> rows;
    std::unique_ptr<omega::ui::PatchPanel> patchPanel;
    std::vector<std::shared_ptr<void>> keepAlive; // the BUFFER button's tap-or-hold timer
};
} // namespace omega::labyrinth
