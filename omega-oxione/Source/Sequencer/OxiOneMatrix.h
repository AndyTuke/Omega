#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <algorithm>
#include <numeric>

namespace omega::oxione
{
struct LaneInfo { const char* name; int low, high, usual; int barFrom, barStep; }; // the last two: of the column editor's eight levels
inline constexpr std::array<LaneInfo, Lane::numKinds> laneInfos { {
    { "Trig", 0, 1, 0, 0, 1 },     { "Note", -24, 24, 0, 0, 1 }, { "Intvl", -12, 12, 0, -3, 1 }, { "Puls", 1, 9, 1, 1, 1 },  { "Vel", 1, 127, 75, 15, 16 },
    { "Oct", -4, 4, 0, -3, 1 },    { "Gate", gate::shortest, gate::legato, 50, 14, 14 }, { "Trig%", 0, 100, 100, 16, 12 }, { "Rtrg", 0, 6, 1, 0, 1 }, { "Glide", 0, 100, 0, 0, 14 },
} };
inline int laneValue (const Lane& lane, int kind, int at) noexcept
{
    const auto& of = laneInfos[(size_t) kind];
    return std::clamp<int> (lane.steps[(size_t) (at & 15)].value, of.low, of.high);
}

// Where one of a matrix's tracks is. Its trigger lane sets the pace, and the other lanes are read each at its own place;
// a step of more than one pulse lasts so many ticks.
struct MatrixWalk
{
    std::int64_t next = -1, visit = 0; // the tick to come; how many trigger steps have been
    int pulse = 0, pulses = 1, pitch = 0;
    std::array<int, Lane::numKinds> places {}, values {};

    // On to a tick: usually the next one, or anywhere in the song.
    void goTo (std::int64_t tick, const Pattern& p, int row, int voiceLuck) noexcept
    {
        if (next != tick)
        {
            next = visit = 0;
            pitch = 0;
            constexpr std::int64_t far = 2048;
            if (tick > far && p.matrix[(size_t) row].restart == 0)
            {
                // The lanes of triggers and pulses come round together; so many whole rounds are left out.
                const auto& t = p.tracks[(size_t) row];
                const auto& l = p.matrix[(size_t) row].lanes[Lane::pulses];
                const std::int64_t round = std::lcm (period (t.direction, t.length()), period (l.direction, l.length()));
                std::int64_t ticks = 0;
                for (std::int64_t v = 0; v < round; ++v)
                    ticks += laneValue (l, Lane::pulses, l.first() + stepAt ((Direction) l.direction.get(), v, l.length(), voiceLuck));
                const auto rounds = (tick - far / 2) / ticks;
                next = rounds * ticks;
                visit = rounds * round;
            }
            else if (tick > far)
                next = tick - far / 2 - (tick - far / 2) % p.matrix[(size_t) row].restart;
            pulse = -1;
            while (next < tick)
                step (p, row, voiceLuck);
        }
        step (p, row, voiceLuck);
    }

private:
    static std::int64_t period (int direction, int length) noexcept
    {
        return direction == (int) Direction::pendulum ? 2 * length : direction == (int) Direction::pong ? std::max (1, 2 * length - 2) : length;
    }

    void step (const Pattern& p, int row, int voiceLuck) noexcept
    {
        const auto& m = p.matrix[(size_t) row];
        const auto& t = p.tracks[(size_t) row];
        const std::int64_t tick = next++, within = m.restart > 0 ? tick % m.restart : tick;
        if (m.restart > 0 && within == 0)
            visit = pulse = 0;
        else if (pulse < 0)
            pulse = 0; // the first of all, or of a round
        else if (++pulse >= pulses)
        {
            pulse = 0;
            ++visit;
        }
        if (pulse > 0)
            return;
        for (int k = 0; k < Lane::numKinds; ++k)
        {
            const auto& lane = m.lanes[(size_t) k];
            int at = 0;
            if (k == Lane::trigger)
                at = t.first() + stepAt ((Direction) t.direction.get(), visit, t.length(), voiceLuck);
            else
            {
                const auto passed = lane.division == 0 || k == Lane::pulses ? visit : (std::int64_t) ((double) within * t.beats() / divisions[std::min<size_t> (lane.division - 1, numDivisions - 1)].beats + 1.0e-6);
                at = lane.first() + stepAt ((Direction) lane.direction.get(), passed, lane.length(), voiceLuck + 100 * k);
            }
            at &= 15;
            places[(size_t) k] = at;
            const int chance = lane.steps[(size_t) at].chance;
            values[(size_t) k] = chance >= 100 || luck (tick, voiceLuck, 91 + (std::uint32_t) k) * 100.0f < (float) chance ? laneValue (lane, k, at) : laneInfos[(size_t) k].usual;
        }
        pulses = std::max (1, values[Lane::pulses]);
        // The interval adds up, trigger by trigger, and goes from one limit to the other.
        if (values[Lane::trigger] != 0 && values[Lane::interval] != 0)
        {
            const int high = std::max<int> (m.low, m.high), low = std::min<int> (m.low, m.high);
            pitch += values[Lane::interval];
            pitch = pitch > high ? low : pitch < low ? high : pitch;
        }
    }
};
} // namespace omega::oxione
