#pragma once

#include <Sequencer/MotionMemory.h>

#include <vector>

namespace omega
{
// Plays and records a MotionMemory: which knobs the sequence holds on the step now playing, and where. A knob's place is its
// share of its travel, 0 to 1; what that means is the instrument's business. A knob turned by hand is free until the next step
// that holds it, and while recording it is written down for one time round. Audio thread only.
class MotionPlayer
{
public:
    // smooth: a bit for each knob that moves within a step. Its lane for where it ends follows those of the knobs, in their order.
    MotionPlayer (int voiceCount, int knobCount, std::uint32_t smooth)
        : knobs (knobCount), endLanes ((std::size_t) knobCount, -1), voices ((std::size_t) voiceCount)
    {
        int next = knobCount;
        for (int k = 0; k < knobCount; ++k)
            if ((smooth >> k & 1u) != 0)
                endLanes[(std::size_t) k] = next++;
        lanes = next;
        for (auto& v : voices)
            v.knobs.resize ((std::size_t) knobCount);
    }
    int numLanes() const noexcept { return lanes; }
    int endLaneOf (int knob) const noexcept { return endLanes[(std::size_t) knob]; }

    void reset() noexcept
    {
        letGo();
        stopWriting();
        stepNow = -1;
    }
    void letGo() noexcept
    {
        for (auto& v : voices)
            v.held = 0;
    }
    void stopWriting() noexcept
    {
        for (auto& v : voices)
            for (auto& k : v.knobs)
                k.toWrite = 0;
    }

    // The pattern has moved on to a step.
    void takeStep (MotionMemory& memory, int pattern, int step) noexcept { takeStep (memory, pattern, step, [step] (int) { return step; }); }
    // The same when voices can be on steps of their own: stepOf (voice).
    template <typename StepOf>
    void takeStep (MotionMemory& memory, int pattern, int step, StepOf&& stepOf) noexcept
    {
        const bool isAnother = pattern != patternNow;
        for (int v = 0; v < (int) voices.size(); ++v)
        {
            const int next = stepOf (v);
            write (memory, v, next, isAnother);
            voices[(std::size_t) v].step = next;
        }
        patternNow = pattern;
        stepNow = step;
        for (int v = 0; v < (int) voices.size(); ++v)
        {
            auto& voice = voices[(std::size_t) v];
            voice.held = 0;
            if (! memory.isOn (pattern, v))
                continue;
            for (int k = 0; k < knobs; ++k)
            {
                auto& knob = voice.knobs[(std::size_t) k];
                const auto kept = memory.move (pattern, v, k, voice.step);
                if (kept == 0 || knob.toWrite > 0)
                    continue;
                voice.held |= 1u << k;
                knob.from = knob.to = shareOfMotion (kept);
                if (const int end = endLaneOf (k); end >= 0)
                    if (const auto until = memory.move (pattern, v, end, voice.step); until != 0)
                        knob.to = shareOfMotion (until);
            }
        }
    }

    // A knob is turned by hand. With a time round above 0, it is written down for so many steps.
    void turn (MotionMemory& memory, int voice, int knob, float share, int timeRound) noexcept
    {
        auto& v = voices[(std::size_t) voice];
        auto& k = v.knobs[(std::size_t) knob];
        v.held &= ~(1u << knob);
        k.byHand = share;
        if (timeRound <= 0 || stepNow < 0)
            return;
        if (k.toWrite == 0)
            k.toWrite = timeRound;
        memory.setOn (patternNow, voice, true);
        memory.setMove (patternNow, voice, knob, v.step, motionOf (share));
        if (const int end = endLaneOf (knob); end >= 0)
            memory.setMove (patternNow, voice, end, v.step, motionOf (share));
    }

    bool holds (int voice, int knob) const noexcept { return (voices[(std::size_t) voice].held >> knob & 1u) != 0; }
    float from (int voice, int knob) const noexcept { return voices[(std::size_t) voice].knobs[(std::size_t) knob].from; } // for one it holds
    float to (int voice, int knob) const noexcept { return voices[(std::size_t) voice].knobs[(std::size_t) knob].to; }
    int step() const noexcept { return stepNow; }

private:
    struct Knob { float from = 0.0f, to = 0.0f, byHand = 0.0f; int toWrite = 0; }; // steps on which it is still to be written down
    struct Voice { std::uint32_t held = 0; int step = 0; std::vector<Knob> knobs; };

    // Knobs turned while recording: where they are at the start of a step and, for those that can move within it, at its end.
    void write (MotionMemory& memory, int voice, int step, bool isAnotherPattern) noexcept
    {
        auto& v = voices[(std::size_t) voice];
        for (int k = 0; k < knobs; ++k)
        {
            auto& knob = v.knobs[(std::size_t) k];
            if (knob.toWrite == 0)
                continue;
            const auto value = motionOf (knob.byHand);
            if (const int end = endLaneOf (k); end >= 0 && stepNow >= 0)
                memory.setMove (patternNow, voice, end, v.step, value);
            if (knob.toWrite = isAnotherPattern ? 0 : knob.toWrite - 1; knob.toWrite > 0)
                memory.setMove (patternNow, voice, k, step, value);
        }
    }

    int knobs, lanes = 0;
    std::vector<int> endLanes;
    std::vector<Voice> voices;
    int patternNow = 0, stepNow = -1;
};
} // namespace omega
