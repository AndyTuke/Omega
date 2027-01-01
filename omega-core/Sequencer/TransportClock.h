#pragma once

#include <Sequencer/Clock.h>
#include <Sequencer/TimelineLock.h>

#include <algorithm>
#include <cmath>

namespace omega
{
// The base clock of a sequencer-based instrument, and where its timing comes from:
//   1. MIDI clock, once pulses are arriving (24 per quarter note; a MIDI stop silences it)
//   2. the host's tempo and position, when host sync is on
//   3. the instrument's own free-running clock
// The output is a 0 or +5 V pulse (half the period high) like any clock jack. Call next() once per
// engine sample; setHostTransport() once per block, and the MIDI hooks at their sample positions.
class TransportClock
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        internal.prepare (sampleRate);
        silenceAfter = (int) (0.25 * sampleRate);
        shortHigh = std::max (1, (int) (0.003 * sampleRate)); // ends before the next pulse up to 800 BPM
        forgottenAfter = silenceAfter + (int) (0.25 * sampleRate);
        reset();
    }

    void reset() noexcept
    {
        internal.reset();
        samplesSincePulse = forgottenAfter;
        midiCount = 0;
        highSamplesLeft = 0;
        midiStopped = false;
        timeline.reset();
    }

    // The sequencer is switched on while the host plays: place it at the next setHostTransport.
    void relock() noexcept { timeline.relock(); forgetStop(); }
    void forgetStop() noexcept { midiStopped = false; } // PLAY was pressed: a MIDI stop holds no longer
    void rejoin() noexcept { timeline.rejoin(); } // its contents were replaced: see TimelineLock

    // The free-running clock's next pulse comes on the next sample: a START button.
    void restartInternal() noexcept { internal.reset(); }
    void setInternalRateHz (double hz) noexcept { internal.setRateHz (hz); }
    void setHostSync (bool on, double pulsesPerQuarter) noexcept
    {
        hostSync = on;
        pulsesPerQuarter = std::max (pulsesPerQuarter, 0.25);
        hostClock.setPulsesPerQuarter (pulsesPerQuarter);
        pulsesPerQuarterNote = pulsesPerQuarter;
    }

    // The host's position at the start of the block; the clock advances it itself per sample.
    void setHostTransport (double ppq, double bpm, bool playing) noexcept
    {
        timeline.observe (ppq, bpm, playing, hostSync && ! isMidiClockActive(), pulsesPerQuarterNote, hostPpq);
        hostPpq = ppq;
        hostBpm = bpm;
        hostPlaying = playing;
        if (playing && samplesSincePulse >= forgottenAfter)
            forgetStop(); // the sender is gone and the song plays
    }

    void midiClockPulse() noexcept
    {
        // A pulse arriving after a long silence starts a fresh count, so beats stay lined up; and it plays without a start.
        // Any other leaves a stop as it is: many senders keep their clock running while they stand still.
        const bool isFirst = samplesSincePulse >= silenceAfter;
        if (isFirst)
        {
            midiCount = 0;
            midiStopped = false;
        }
        lastPulseInterval = std::max (samplesSincePulse, 1);
        samplesSincePulse = 0;

        // The first pulse after a silence measured the silence, not the tempo. Steps of several pulses end half way by the
        // count; a step of one has no half way, so its first is short, or it would run into the second and swallow it.
        const int perStep = std::max (1, (int) std::lround (24.0 / pulsesPerQuarterNote));
        if (midiStopped)
            return;
        if (midiCount % perStep == 0)
            highSamplesLeft = isFirst && perStep == 1 ? shortHigh : std::max (1, lastPulseInterval * perStep / 2);
        else if (midiCount % perStep == (perStep + 1) / 2)
            highSamplesLeft = 0;
        ++midiCount;
    }
    void midiStart() noexcept { midiCount = 0; midiStopped = false; }
    void midiContinue() noexcept { midiStopped = false; }
    void midiStop() noexcept { midiStopped = samplesSincePulse < forgottenAfter; highSamplesLeft = 0; } // only from a sender whose clock it follows

    // True once after the host transport starts, loops or jumps while this clock follows it, with the
    // last pulse number the timeline has already played: see TimelineLock.
    bool takeTimelineLock (std::int64_t& lastPulse) noexcept { return timeline.take (lastPulse); }

    bool isMidiClockActive() const noexcept { return samplesSincePulse < silenceAfter; }
    // Lasts when the clock falls silent too, or the instrument would go on at its own tempo: until a start, a continue, a
    // clock that comes back, PLAY, or a song that plays.
    bool isMidiStopped() const noexcept { return midiStopped; }

    float next() noexcept
    {
        if (samplesSincePulse < forgottenAfter)
            ++samplesSincePulse;

        if (isMidiClockActive())
        {
            if (midiStopped || highSamplesLeft <= 0)
                return 0.0f;
            --highSamplesLeft;
            return clockHighVolts;
        }

        if (hostSync)
        {
            const float out = hostClock.at (hostPpq, hostPlaying);
            if (hostPlaying)
                hostPpq += hostBpm / 60.0 / sampleRate;
            return out;
        }
        return internal.next();
    }

private:
    double sampleRate = 48000.0, hostPpq = 0.0, hostBpm = 120.0, pulsesPerQuarterNote = 4.0;
    bool hostSync = false, hostPlaying = false, midiStopped = false;
    InternalClock internal;
    HostClock hostClock;
    TimelineLock timeline;
    int samplesSincePulse = 1 << 30, silenceAfter = 12000, shortHigh = 144, forgottenAfter = 24000, midiCount = 0, highSamplesLeft = 0, lastPulseInterval = 1000;
};
} // namespace omega
