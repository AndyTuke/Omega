#pragma once

#include <UI/PanelEditor.h>

namespace omega::pro1
{
class Pro1Processor;

// The Pro-1's front panel: white lettering and frames on black, a slide switch for every choice, and a row of fifteen
// sockets along the top. Two small switches under the frames, which the original does not have, step the sequencer and
// the arpeggiator with the song.
class Pro1Editor : public omega::ui::PanelEditor
{
public:
    explicit Pro1Editor (Pro1Processor&);

private:
    void addKnobs();
    void addSwitches();
    void addJacks();
};
} // namespace omega::pro1
