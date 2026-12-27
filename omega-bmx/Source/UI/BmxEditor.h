#pragma once

#include <UI/DrumPanel.h>

#include "Audio/BmxParams.h"

#include <array>

namespace omega::bmx
{
class BmxProcessor;

// The front panel, laid out from the owner's picture of the original: the same keys, knobs and faders in the same places,
// and no sockets, which are at the back there.
class BmxEditor : public omega::ui::DrumPanel
{
public:
    explicit BmxEditor (BmxProcessor&);

private:
    static constexpr int numAssignable = (int) std::size (assignable);

    std::optional<PadSound> padSound (int pad) const override;
    bool padsNameDrums() const override { return true; }
    void useChannelKey (int card, bool secondary) override;
    juce::String channelKeyHint (int card) const override;
    std::optional<juce::Colour> channelKeyLight (int card) const override;
    std::vector<Setting> soundSettings() override;

    std::array<std::array<omega::ui::PanelKnob*, numAssignable>, numCards> assigned {}; // one of each four is shown
};
} // namespace omega::bmx
