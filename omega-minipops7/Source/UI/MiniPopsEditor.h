#pragma once

#include <UI/StepKeyPanel.h>

namespace omega::minipops7
{
class MiniPopsProcessor;

// The front panel, laid out from the owner's picture of Behringer's version, with its controls and sockets and no others.
class MiniPopsEditor : public omega::ui::StepKeyPanel
{
public:
    explicit MiniPopsEditor (MiniPopsProcessor&);

private:
    static Layout keysLayout();
    bool isWriting() const override;
    juce::String groupHint() const override;
    void addSound();
    void addInstrumentAndMode();
    void addSockets();

    MiniPopsProcessor& processor;
};
} // namespace omega::minipops7
