#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <functional>
#include <memory>

namespace omega::ui
{
// One line at the foot of the editor that says what the control under the mouse is and what it is
// set to (docs/design-ui-family.md: every control reports to the status bar).
class StatusBar : public juce::Component
{
public:
    void show (const juce::String& text);
    void paint (juce::Graphics&) override;

private:
    juce::String message;
};

// A knob wired to one parameter, with its name underneath. Drag to turn, double-click for the default.
class PanelKnob : public juce::Component
{
public:
    PanelKnob (juce::AudioProcessorValueTreeState&, const juce::String& parameterId, const juce::String& label,
               int diameter, StatusBar&);

    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { announce(); }
    void mouseDrag (const juce::MouseEvent&) override { announce(); }
    void mouseExit (const juce::MouseEvent&) override;

    // Size of the whole component for a knob of this diameter.
    static juce::Rectangle<int> boundsFor (juce::Point<int> knobCentre, int diameter, const juce::String& label);

private:
    void announce();

    juce::RangedAudioParameter* parameter = nullptr;
    StatusBar& status;
    juce::String label;
    int diameter;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// A round LED you click. What a click means is up to the owner: toggle, hold, press or cycle.
class LedButton : public juce::Component
{
public:
    LedButton (const juce::String& label, juce::Colour litColour, int ledDiameter = 24);

    std::function<void (bool secondary)> onDown; // secondary: right-click or shift-click
    std::function<void()> onUp;
    std::function<void (int direction)> onWheel;

    void setLit (bool);
    bool isLit() const noexcept { return lit; }
    void setReadout (const juce::String&);   // small text under the label (a scale name, a count)
    void setHint (const juce::String& text, StatusBar* bar) { hint = text; status = bar; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    juce::String label, readout, hint;
    juce::Colour colour;
    int led;
    bool lit = false, down = false;
    StatusBar* status = nullptr;
};

// A parameter that acts when it goes from off to on (a panel button). Raising it holds it on long
// enough for the audio thread to see it in at least one block, then lets it go.
class ButtonPulse : private juce::Timer
{
public:
    ButtonPulse (juce::AudioProcessorValueTreeState&, const juce::String& parameterId);
    ~ButtonPulse() override;
    void fire();

private:
    void timerCallback() override;
    juce::RangedAudioParameter* parameter = nullptr;
};

// A row of eight lights for one bank of a sequencer: bits on, the play head, the write head, and
// steps beyond the sequence's length dimmed. The word is the one the processor publishes.
class StepRow : public juce::Component, private juce::Timer
{
public:
    StepRow (std::function<std::uint32_t()> bankWord, std::function<std::uint32_t()> triggerCount);

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    std::function<std::uint32_t()> word, triggers;
    std::uint32_t shownWord = 0, shownTriggers = 0;
    juce::uint32 flashUntil = 0;
};
} // namespace omega::ui
