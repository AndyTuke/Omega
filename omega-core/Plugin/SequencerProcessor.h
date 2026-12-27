#pragma once

#include <Plugin/SynthProcessor.h>

#include <array>

namespace omega
{
// The shell of a sequencer with no sound of its own: it plays what its sockets reach, and sends its rows' notes to the
// host. Its product is declared with sendingNotes().
class SequencerProcessor : public SynthProcessor
{
public:
    using SynthProcessor::SynthProcessor;

protected:
    // Once per sample for each row, from tickEngine. A note is -1 while the row is silent; strike changes at each new one.
    void playRow (size_t row, int channel, int note, unsigned strike) noexcept
    {
        auto& now = rows[row];
        if (note == now.note && strike == now.strike)
            return;
        if (now.note >= 0)
            sendNote (now.channel, now.note, false);
        if (note >= 0)
            sendNote (channel, note, true);
        now = { note, channel, strike };
    }

private:
    struct Row { int note = -1, channel = 1; unsigned strike = 0; };
    std::array<Row, 16> rows;
};
} // namespace omega
