#pragma once

#include <UI/StepKeyPanel.h>

namespace omega::rd78
{
class Rd78Processor;

// The front panel, laid out from the owner's picture of Behringer's version, with its controls and sockets and no others.
// In RHYTHM the step keys choose the machine's own rhythms, and a right-click mutes what is printed under a key.
class Rd78Editor : public omega::ui::StepKeyPanel
{
public:
    explicit Rd78Editor (Rd78Processor&);

private:
    static Layout keysLayout();
    void addSound();
    void addChoosers();
    void addSockets();

    int mode() const { return choiceOf ("mode"); }
    void chooseRhythm (int key); // 0: the Waltz, on FUNCTION
    juce::String rhythmTitle() const;

    bool isWriting() const override;
    bool canEdit() const override;
    bool useKey (int key, bool secondary) override;
    juce::String otherKeyHint (int key) const override;
    std::optional<std::uint32_t> otherLights() const override;
    bool useFunction() override;
    juce::String otherFunctionHint() const override;
    std::optional<bool> otherFunctionLight() const override;
    bool useClear() override;
    juce::String otherClearHint() const override;
    void changeGroup() override;
    bool isSecondGroup() const override;
    juce::String groupHint() const override;

    Rd78Processor& processor;
    omega::ui::ButtonPulse manual;
};
} // namespace omega::rd78
