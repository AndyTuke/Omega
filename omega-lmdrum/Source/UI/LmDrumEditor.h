#pragma once

#include <UI/DrumPanel.h>

namespace omega::lmdrum
{
class LmDrumProcessor;

// The front panel, laid out from the owner's picture of the original: the same keys, knobs and sliders in the same places,
// and no sockets, which are at the back there.
class LmDrumEditor : public omega::ui::DrumPanel
{
public:
    explicit LmDrumEditor (LmDrumProcessor&);

private:
    std::optional<PadSound> padSound (int pad) const override;
    void useOtherPad (int) override { percussion = ! percussion; }
    bool isOtherPadLit (int) const override { return percussion; }
    juce::String otherPadHint (int) const override;
    void useChannelKey (int channel, bool secondary) override;
    juce::String channelKeyHint (int channel) const override;
    std::optional<juce::Colour> channelKeyLight (int channel) const override;
    std::vector<Setting> soundSettings() override;
    void addMenuSettings (std::vector<Setting>&) override;

    bool percussion = false; // the upper pads play what is printed over them
};
} // namespace omega::lmdrum
