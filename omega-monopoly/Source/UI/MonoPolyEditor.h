#pragma once

#include <UI/PanelEditor.h>

namespace omega::monopoly
{
class MonoPolyProcessor;

// The MonoPoly's front panel: blue plates on black, a row for each oscillator with yellow caps on its knobs, slide switches,
// and the coloured keys that choose how the keyboard is shared out. No sockets, as the original's front has none. Two small
// switches under the plates, which the original does not have, step the arpeggiator with the song.
class MonoPolyEditor : public omega::ui::PanelEditor
{
public:
    explicit MonoPolyEditor (MonoPolyProcessor&);

private:
    void addKnobs();
    void addSwitches();
    void addKeys();
    void addLamps();
    MonoPolyProcessor& synth;
};
} // namespace omega::monopoly
