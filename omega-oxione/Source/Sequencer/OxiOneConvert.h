#pragma once

#include "Sequencer/OxiOneStages.h"

// From one kind of sequence to another, keeping the music as far as the other can hold it.
namespace omega::oxione::convert
{
using Steps = std::array<Step, maxSteps>;

// A tune's steps become a DOMINO's triggers, and what they play its notes in the same order.
inline void toDomino (Pattern& p) noexcept
{
    auto& triggers = p.steps[0];
    auto& notes = p.steps[1];
    notes.fill (Step());
    int count = 0;
    for (int i = p.tracks[0].first(); i < std::min (64, p.tracks[0].first() + p.tracks[0].length()) && count < 32; ++i)
        if (auto& s = triggers[(size_t) i]; s.isOn())
        {
            notes[(size_t) count] = s;
            notes[(size_t) count++].changeSound ([] (Sound& w) { w.trig = when::always; w.repeats = w.duration = 1; w.offset = 0; w.muted = false; });
        }
    p.tracks[0].init = (std::uint8_t) std::min<int> (p.tracks[0].init, 63);
    p.tracks[0].end = (std::uint8_t) std::min<int> (p.tracks[0].end, 63);
    p.tracks[1].init = 0;
    p.tracks[1].end = (std::uint8_t) (count > 0 ? count - 1 : pageSteps - 1);
    p.tracks[1].direction = 0;
}

inline void fromDomino (Pattern& p) noexcept
{
    const auto notes = p.steps[1];
    const auto& t = p.tracks[1];
    int count = 0;
    for (auto& s : p.steps[0])
        if (s.isOn())
        {
            const auto& from = notes[(size_t) (t.first() + count++ % t.length())];
            const auto trigger = s.getSound();
            s = from;
            s.changeSound ([&] (Sound& w) { w.trig = trigger.trig; w.repeats = trigger.repeats; w.duration = trigger.duration; w.offset = trigger.offset; w.muted = w.muted || trigger.muted; });
        }
    p.steps[1].fill (Step());
}

// Each note with the rest after it becomes one stage of a SAGA; a longer rest, more than one.
inline void toSaga (Pattern& p) noexcept
{
    const auto was = p.steps[0];
    const int first = p.tracks[0].first(), end = first + p.tracks[0].length();
    p.steps[0].fill (Step());
    int count = 0;
    for (int i = first; i < end && count < Stages::most;)
    {
        auto& to = p.steps[0][(size_t) count++];
        to = was[(size_t) i];
        int lasts = 1;
        for (++i; i < end && lasts < 15 && ! was[(size_t) i].isOn(); ++i)
            ++lasts;
        to.changeSound ([lasts] (Sound& w)
        {
            w.duration = lasts;
            if (w.gate <= gate::longest)
                w.gate = std::max<int> (gate::shortest, w.gate / lasts);
        });
    }
    p.tracks[0].init = 0;
    p.tracks[0].end = (std::uint8_t) (count - 1);
}

inline void fromSaga (Pattern& p) noexcept
{
    const auto was = p.steps[0];
    const int first = p.tracks[0].first(), end = std::min<int> (Stages::most, first + p.tracks[0].length());
    p.steps[0].fill (Step());
    int at = 0;
    for (int i = first; i < end && at < maxSteps; ++i)
    {
        const int lasts = was[(size_t) i].getSound().duration;
        if (was[(size_t) i].isOn())
        {
            auto& to = p.steps[0][(size_t) at];
            to = was[(size_t) i];
            to.changeSound ([lasts] (Sound& w)
            {
                w.duration = 1;
                if (w.gate <= gate::longest)
                    w.gate = std::min<int> (gate::longest, w.gate * lasts);
            });
        }
        at += lasts;
    }
    p.tracks[0].init = 0;
    p.tracks[0].end = (std::uint8_t) (std::clamp (at, 1, maxSteps) - 1);
}
} // namespace omega::oxione::convert
