#pragma once

#include <UI/PanelEditor.h>

namespace omega::sy1
{
class Sy1Processor;

// The SY-1's front panel: two framed channels side by side on black, eight lit faders in each, and a row of sockets above.
// One small lever under the frames, which the original does not have, says whether MIDI notes carry a pitch.
class Sy1Editor : public omega::ui::PanelEditor
{
public:
    explicit Sy1Editor (Sy1Processor&);

private:
    void addChannel (int channel);
    void addJacks();

    Sy1Processor& processor;
};
} // namespace omega::sy1
