#pragma once

#include <UI/EditorBase.h>
#include <UI/OmegaLookAndFeel.h>
#include <UI/PanelControls.h>
#include <UI/TopBar.h>
#include <UI/PatchPanel.h>
#include <UI/Theme.h>

#include <memory>
#include <vector>

namespace omega::labyrinth
{
class LabyrinthProcessor;

// The Labyrinth front panel: knobs, LED buttons, the two rows of sequencer lights and the patch bay,
// laid out in the original's sections at one reference size that scales as a whole. Every control is
// a parameter (or a cable parameter), so the editor only ever talks to the audio thread through the
// host's parameter system, and reads the sequencer lights from values the audio thread publishes.
class LabyrinthEditor : public omega::EditorBase, private juce::Timer
{
public:
    explicit LabyrinthEditor (LabyrinthProcessor&);
    ~LabyrinthEditor() override;

    void resized() override;
    omega::ui::PatchPanel* patchPanel() noexcept override { return patchArea.get(); }
    void showInside (omega::ui::StatusBar& windowStatus) override;
    juce::Component* presetSelector() noexcept override { return &topBar->presets; }

    static constexpr int referenceWidth = omega::ui::size::panelWidth;
    static constexpr int referenceHeight = omega::ui::size::editorHeight;

private:
    class Content;

    // A knob centred at (x, y), its printed name centred at (labelX, labelY).
    void addKnob (int knob, const juce::String& label, int x, int y, int diameter, int labelX, int labelY);
    // A button whose face is centred at (x, y); its label is printed above it.
    omega::ui::LedButton& addLed (const juce::String& label, int x, int y, omega::ui::LedButton::Look, juce::Colour, int diameter = 20, int width = 54);
    void addToggle (const juce::String& id, const juce::String& label, int x, int y, int width = 54);
    void addHold (const juce::String& id, const juce::String& label, int x, int y, omega::ui::LedButton::Look, juce::Colour, int diameter);
    void addBitShift (const juce::String& number, int x, int y);
    void addPress (const juce::String& id, const juce::String& label, int x, int y, omega::ui::LedButton::Look, juce::Colour);
    void addOrderSwitch();
    void addScaleAndHostButtons();
    void addBufferButton (int x, int y);
    void addSequencerRows();
    void addPatchBay();
    void checkNothingOverlaps() const;
    void timerCallback() override;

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
    std::vector<std::unique_ptr<omega::ui::ThreeWaySwitch>> switches;
    std::unique_ptr<omega::ui::PatchPanel> patchArea;
    omega::ui::LedButton* runPad = nullptr;
    std::unique_ptr<omega::ui::IndicatorLight> midiLight;
    std::unique_ptr<omega::ui::TopBar> topBar;
    bool insideAnother = false;
    std::vector<std::shared_ptr<void>> keepAlive; // the BUFFER button's tap-or-hold timer
};
} // namespace omega::labyrinth
