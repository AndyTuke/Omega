#pragma once

#include "Audio/MonoPolyParams.h"

#include <Sequencer/HeldKeys.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::monopoly
{
// Up to four notes counted up from the lowest: what CHORD MEMORY keeps.
struct Chord
{
    std::array<std::uint8_t, numVcos> up { 0, 3, 7, 10 };
    int count = 4;

    // One number, so that it crosses between threads whole.
    std::uint32_t packed() const noexcept
    {
        std::uint32_t v = (std::uint32_t) count << 28;
        for (size_t i = 0; i < up.size(); ++i)
            v |= (std::uint32_t) (up[i] & 127) << (7 * i);
        return v;
    }
    static Chord unpacked (std::uint32_t v) noexcept
    {
        Chord c;
        c.count = std::clamp ((int) (v >> 28), 1, numVcos);
        for (size_t i = 0; i < c.up.size(); ++i)
            c.up[i] = (std::uint8_t) ((v >> (7 * i)) & 127);
        return c;
    }
};

// Shares the four oscillators out among the keys. They have one filter and one amplifier between them, so a released note
// stays on until all are released, unless AUTO DAMP takes its oscillator away. With the effects on, oscillators work in
// groups that cannot be parted: all four, or two pairs.
class KeyAssigner
{
public:
    void setUp (KeyAssign newMode, int newGroups, bool damp) noexcept
    {
        autoDamp = damp;
        if (newMode == mode && newGroups == groups)
            return;
        mode = newMode;
        groups = newGroups;
        turn = 0;
        shareOutAgain();
    }
    void press (int note) noexcept
    {
        const bool first = keys.size() == 0;
        keys.press (note);
        if (mode == assignPoly)
            takeOne (note, first);
        else
            share();
    }
    void release (int note) noexcept
    {
        if (! keys.has (note))
            return;
        keys.release (note);
        if (keys.size() == 0)
            return; // the last sound rings on
        if (mode != assignPoly)
            share();
        else if (autoDamp)
            for (int v = 0; v < numVcos; ++v)
                if (notes[(size_t) v] == note)
                    on[(size_t) v] = false;
    }
    void releaseAll() noexcept { keys.clear(); }
    void reset() noexcept { keys.clear(); on = {}; notes = { 60, 60, 60, 60 }; turn = 0; }

    // The held keys become the chord.
    void remember() noexcept
    {
        if (keys.size() == 0)
            return;
        const int root = keys.lowest();
        chord.count = 0;
        for (int note = root; note >= 0 && chord.count < numVcos; note = keys.above (note))
            chord.up[(size_t) chord.count++] = (std::uint8_t) (note - root);
        keys.clear();
        keys.press (root);
    }
    void setChord (const Chord& c) noexcept { chord = c; }
    const Chord& getChord() const noexcept { return chord; }

    bool anyHeld() const noexcept { return keys.size() > 0; }
    const HeldKeys& held() const noexcept { return keys; }
    int noteOf (int vco) const noexcept { return notes[(size_t) vco]; }
    bool isOn (int vco) const noexcept { return on[(size_t) vco]; }

private:
    int groupOf (int vco) const noexcept { return vco * groups / numVcos; }
    void give (int group, int note, bool sounding = true) noexcept
    {
        for (int v = 0; v < numVcos; ++v)
            if (groupOf (v) == group)
            {
                if (sounding)
                    notes[(size_t) v] = note;
                on[(size_t) v] = sounding;
            }
    }
    int noteOfGroup (int group) const noexcept { return notes[(size_t) (group * numVcos / groups)]; }
    bool groupIsOn (int group) const noexcept { return on[(size_t) (group * numVcos / groups)]; }

    // POLY: each key takes the next oscillator round that is not holding one.
    void takeOne (int note, bool first) noexcept
    {
        for (int g = 0; g < groups; ++g)
            if (first || ! keys.has (noteOfGroup (g)) || noteOfGroup (g) == note)
                give (g, 0, false); // what was ringing on makes way
        int chosen = turn % groups;
        for (int i = 0; i < groups; ++i)
            if (const int g = (turn + i) % groups; ! groupIsOn (g))
            {
                chosen = g;
                break;
            }
        give (chosen, note);
        turn = (chosen + 1) % groups;
    }
    void share() noexcept
    {
        if (keys.size() == 0)
            return;
        if (mode == assignChord)
        {
            for (int v = 0; v < numVcos; ++v)
            {
                on[(size_t) v] = v < chord.count;
                if (v < chord.count)
                    notes[(size_t) v] = std::min (127, keys.last() + chord.up[(size_t) v]);
            }
            return;
        }
        // The last keys pressed, in the order they were.
        std::array<int, numVcos> latest {};
        const int count = mode == assignUnison ? 1 : std::min (keys.size(), groups);
        for (int i = 0; i < count; ++i)
            latest[(size_t) i] = keys.at (keys.size() - count + i);
        for (int g = 0; g < groups; ++g)
            if (count <= 2)
                give (g, latest[(size_t) (g * count / groups)]);
            else
                give (g, latest[(size_t) std::min (g, count - 1)], g < count);
    }
    void shareOutAgain() noexcept
    {
        if (keys.size() == 0)
            return;
        if (mode != assignPoly)
            return share();
        on = {};
        const int count = std::min (keys.size(), groups);
        for (int i = 0; i < count; ++i)
            give (i, keys.at (keys.size() - count + i));
        turn = count % groups;
    }

    HeldKeys keys;
    Chord chord;
    KeyAssign mode = assignUnison;
    int groups = numVcos, turn = 0;
    bool autoDamp = true;
    std::array<int, numVcos> notes { 60, 60, 60, 60 };
    std::array<bool, numVcos> on {};
};
} // namespace omega::monopoly
