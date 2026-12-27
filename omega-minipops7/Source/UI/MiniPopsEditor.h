#pragma once

#include <UI/StepBoxPanel.h>

namespace omega::minipops7
{
class MiniPopsProcessor;

// The front panel, laid out from the owner's picture of Behringer's version, with its controls and sockets and no others.
class MiniPopsEditor : public omega::ui::StepBoxPanel
{
public:
    explicit MiniPopsEditor (MiniPopsProcessor&);

private:
    juce::String groupHint() const override;
    void addSwitches();
    void addInstruments();
};
} // namespace omega::minipops7
