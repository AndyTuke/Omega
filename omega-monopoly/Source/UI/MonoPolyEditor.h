#pragma once

#include <UI/PanelEditor.h>

namespace omega::monopoly
{
class MonoPolyProcessor;

// The MonoPoly's front panel: blue plates on black, a row for each oscillator with yellow caps on its knobs, slide switches,
// and the coloured keys that choose how the keyboard is shared out. The
// sockets of its back are along the bottom edge, and beside them two small switches, which the original does not have, to
// step the arpeggiator with the song.
class MonoPolyEditor : public omega::ui::PanelEditor
{
public:
    explicit MonoPolyEditor (MonoPolyProcessor&);

private:
    void addKnobs();
    void addSwitches();
    void addKeys();
    void addSockets();
    void addLamps();
    MonoPolyProcessor& synth;
};
} // namespace omega::monopoly
