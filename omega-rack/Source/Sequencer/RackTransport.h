#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>
#include <cmath>
#include <utility>

namespace omega::rack
{
// The one song position, tempo and play state every device in the rack follows: the DAW's while there is one, else the
// rack's own (its TEMPO, and PLAY and STOP, always from the start of the song). The devices take it for their host's play
// head, so they start together, stay in step and need no code of their own for it.
//
// In a DAW, STOP stops the devices while the song goes on, and PLAY brings them back where the song is.
class RackTransport : public juce::AudioPlayHead
{
public:
    // --- Any thread. PLAY and STOP; which of the two switches they work depends on who leads.
    bool isLedByDaw() const noexcept { return ledByDaw.load (std::memory_order_relaxed); }
    bool isSwitchedOn() const noexcept { return isLedByDaw() ? ! silenced.load() : playing.load(); }
    void setSwitchedOn (bool on) noexcept
    {
        if (isLedByDaw())
            silenced = ! on;
        else
            playing = on;
    }
    bool isRunning() const noexcept { return runningView.load (std::memory_order_relaxed); } // the devices play now
    double tempoShown() const noexcept { return tempoView.load (std::memory_order_relaxed); } // 0: the DAW gives none
    // Before any audio has run: whether a DAW is expected.
    void expectDaw (bool daw) noexcept { ledByDaw = daw; }

    // Audio about to start afresh: a song under way starts again from its beginning, as the devices do.
    void prepare() noexcept
    {
        position = {};
        clockWait = 0;
        sinceClock = 1.0e9;
    }

    // --- Audio thread, at the start of each block. daw: the host's play head, or null in the Standalone.
    void beginBlock (const juce::AudioPlayHead* daw, double ownTempo, int numSamples, double sampleRate) noexcept
    {
        const bool wasRunning = position.getIsPlaying();
        juce::Optional<PositionInfo> given;
        if (daw != nullptr)
            given = daw->getPosition();
        ledByDaw.store (given.hasValue(), std::memory_order_relaxed);
        if (given.hasValue())
        {
            position = *given;
            position.setIsPlaying (given->getIsPlaying() && ! silenced.load());
            const auto bpm = given->getBpm();
            tempo = bpm.hasValue() && std::isfinite (*bpm) && *bpm >= 10.0 && *bpm <= 1000.0 ? *bpm : 0.0;
        }
        else
        {
            const bool plays = playing.load();
            tempo = ownTempo;
            if (plays && ! wasRunning)
            {
                quarters = 0.0;
                clockWait = sinceClock < clockGone * sampleRate ? (int) (longestWait * sampleRate) : 0;
            }
            if (plays && clockWait > 0)
            {
                waitForClock();
                clockWait -= numSamples;
            }
            else
            {
                position = {};
                position.setIsPlaying (plays);
                position.setBpm (tempo);
                position.setPpqPosition (quarters);
                if (plays)
                    quarters += numSamples / sampleRate * tempo / 60.0; // where the next block starts
            }
        }
        if (sinceClock < sampleRate)
            sinceClock += numSamples;
        tempoView.store (tempo, std::memory_order_relaxed);
        runningView.store (position.getIsPlaying(), std::memory_order_relaxed);
    }

    double tempoNow() const noexcept { return tempo; }
    juce::Optional<PositionInfo> getPosition() const override { return position; }

    // MIDI clock, which the devices follow before any play head. It reaches them only while the rack is switched on, or
    // STOP would not stop them.
    enum class Pass { no, yes, afterStarting }; // the last: the devices must hear at once, in mid-block, that the song plays
    Pass takeClockMessage (const juce::MidiMessage& m, double sampleRate) noexcept
    {
        if (m.isMidiClock())
        {
            sinceClock = 0;
            clockWait = 0;
        }
        else if (! isLedByDaw() && (m.isMidiStart() || m.isMidiContinue()))
        {
            wasOn = true;
            if (! playing.exchange (true))
            {
                quarters = 0.0;
                clockWait = (int) (longestWait * sampleRate);
                waitForClock();
                return Pass::afterStarting;
            }
        }
        else if (! isLedByDaw() && m.isMidiStop())
        {
            playing = false;
            wasOn = false;
            return Pass::yes;
        }
        return isSwitchedOn() ? Pass::yes : Pass::no;
    }

    // PLAY or STOP was pressed while a MIDI clock runs: what the devices must be told, so that they stop at once and start
    // together. Once per block.
    enum class Tell { nothing, start, goOn, stop };
    Tell takeSwitch (double sampleRate) noexcept
    {
        const bool on = isSwitchedOn();
        if (std::exchange (wasOn, on) == on || sinceClock > clockGone * sampleRate)
            return Tell::nothing;
        return ! on ? Tell::stop : isLedByDaw() ? Tell::goOn : Tell::start;
    }

private:
    static constexpr double clockGone = 0.5, longestWait = 0.1; // seconds

    // The sender of a MIDI clock says when the first step comes, so the song stands just before its start, playing, until a
    // pulse arrives or it is plain that none will. (The slowest tempo there is, since a device counts on by itself.)
    void waitForClock() noexcept
    {
        position = {};
        position.setIsPlaying (true);
        position.setBpm (1.0);
        position.setPpqPosition (-0.005);
    }

    std::atomic<bool> playing { false }, silenced { false }, ledByDaw { false }, runningView { false };
    std::atomic<double> tempoView { 120.0 };

    // Audio thread.
    PositionInfo position;
    double quarters = 0.0, tempo = 120.0;
    double sinceClock = 1.0e9; // samples since the last MIDI clock pulse
    int clockWait = 0;
    bool wasOn = false;
};
} // namespace omega::rack
