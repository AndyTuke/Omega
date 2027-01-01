#pragma once

#include "Sequencer/Sp12Kit.h"

#include <Plugin/FactoryPreset.h>

#include <cstring>
#include <vector>

namespace omega::sp12
{
// A preset is a kit: how loud and how high each sound is, and through which channel it goes. The segments, the songs and the
// player's own sounds stay as they are.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "As It Left The Shop", { { "volume", 0.73f } }, {} },
        { "Down A Third",        { { "tempo",  88.0f }, { "volume", 0.70f } }, {} },
        { "Slow And Dusty",      { { "tempo",  82.0f }, { "volume", 0.66f } }, {} },
        { "Small And Quick",     { { "tempo", 118.0f }, { "volume", 0.83f } }, {} },
        { "No Filters",          { { "tempo", 104.0f }, { "volume", 0.97f } }, {} },
        { "Electric Evening",    { { "tempo", 112.0f }, { "volume", 0.73f } }, {} },
    };
    return presets;
}

inline Kit kitOf (const char* preset) noexcept
{
    Kit k;
    const auto is = [preset] (const char* name) { return std::strcmp (preset, name) == 0; };
    // Everything tuned by so many places, the cymbals' decay by so many.
    const auto move = [&k] (int tune, int decay)
    {
        for (auto& p : k.now)
        {
            p.tune = (std::uint8_t) std::clamp (p.tune + tune, 0, topTune);
            p.decay = (std::uint8_t) std::clamp (p.decay + decay, 0, topTune);
        }
    };
    const auto level = [&k] (std::initializer_list<int> sounds, int to) { for (const int s : sounds) k.now[(std::size_t) s].level = (std::uint8_t) to; };
    if (is ("Down A Third"))
    {
        move (-4, 1);
        level ({ bass1, bass2 }, 25);
    }
    else if (is ("Slow And Dusty"))
    {
        move (-7, 2);
        // The cymbals tuned down as well, which is where the grit is, and the snares through the darker channels.
        for (const int s : { (int) hihat1, (int) hihat2, (int) hihat3, (int) ride1, (int) ride2, (int) crash })
        {
            k.now[(std::size_t) s].setUsesDecay (false);
            k.now[(std::size_t) s].setOutput (4);
        }
        k.now[snare1].setOutput (2);
        k.now[snare2].setOutput (2);
        level ({ bass1, bass2, snare1, snare2 }, 28);
        level ({ hihat1, hihat2, hihat3 }, 20);
    }
    else if (is ("Small And Quick"))
    {
        move (5, -4);
        level ({ bass1, bass2 }, 23);
        level ({ hihat1, hihat2, hihat3 }, 20);
    }
    else if (is ("No Filters"))
    {
        int next = 6;
        for (auto& p : k.now)
            p.setOutput (next = 13 - next);
        level ({ hihat1, hihat2, hihat3, crash, ride1, ride2 }, 21);
        level ({ bass1, bass2, snare1, snare2 }, 30); // two channels for everything cut a good deal short
    }
    else if (is ("Electric Evening"))
    {
        level ({ elSnare1, elSnare2, elTom1, elTom2, elTom3, elTom4, claps1 }, 29);
        level ({ snare1, snare2, tom1, tom2, tom3, tom4 }, 19);
        move (-2, 0);
    }
    k.mixes.fill (k.now);
    return k;
}
} // namespace omega::sp12
