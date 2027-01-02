#pragma once

#include <Audio/DcBlocker.h>
#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace omega
{
// Takes sounds out of a drum machine's mix on their way into it, for the outputs of their own that a DAW has for them. What
// comes out there is the sound as the mix would have had it, before what the mix does to all of it. An engine gives each sound
// to split() and mixes what that gives back, then calls finish() once. With none taken it costs next to nothing.
class SeparateOutputs
{
public:
    static constexpr int most = 16;

    void prepare (double sampleRate) noexcept
    {
        for (std::size_t i = 0; i < fades.size(); ++i)
        {
            fades[i].prepare (sampleRate);
            fades[i].next ((taken >> i & 1u) != 0); // where it stands now is taken at once; a switch after this fades
        }
        for (auto& pair : centres)
            for (auto& c : pair)
                c.prepare (sampleRate);
        inMix.fill (1.0f);
        raw.fill ({});
        out.fill ({});
        active = taken;
    }

    void setTaken (std::uint32_t sounds) noexcept { taken = sounds; active |= sounds; } // a bit for each sound with an output of its own
    std::uint32_t getTaken() const noexcept { return taken; }
    bool isActive() const noexcept { return active != 0; } // also while the last one fades back into the mix

    // The sound in, what is left of it for the mix out.
    StereoSample split (int sound, StereoSample s) noexcept
    {
        const auto i = (std::size_t) sound;
        if ((active >> i & 1u) == 0)
            return s;
        const float share = fades[i].next ((taken >> i & 1u) != 0);
        if (share <= 0.0f && (taken >> i & 1u) == 0)
            active &= ~(1u << i);
        raw[i] = s * share;
        inMix[i] = 1.0f - share;
        return s * (1.0f - share);
    }
    float shareInMix (int sound) const noexcept { return inMix[(std::size_t) sound]; } // after split(): 1 is all of it
    float split (int sound, float s) noexcept { return split (sound, StereoSample (s)).left; }

    // After every sound: gain is what the mix's own volume would have made of it.
    void finish (float gain) noexcept
    {
        if ((active | sounding) == 0)
            return;
        for (std::size_t i = 0; i < out.size(); ++i)
            if (((active | sounding) >> i & 1u) != 0)
            {
                out[i] = { centres[i][0].process (raw[i].left) * gain, centres[i][1].process (raw[i].right) * gain };
                raw[i] = {}; // one the engine leaves out next time is silent
                if ((active >> i & 1u) == 0)
                    out[i] = {};
            }
        sounding = active;
    }
    // For an engine that makes its sounds at another rate and brings them up itself.
    void set (int sound, StereoSample s) noexcept { out[(std::size_t) sound] = s; }

    StereoSample sound (int index) const noexcept { return out[(std::size_t) index]; }

private:
    std::uint32_t taken = 0, active = 0, sounding = 0;
    std::array<SwitchFade, most> fades;
    std::array<std::array<DcBlocker, 2>, most> centres;
    std::array<StereoSample, most> raw {}, out {};
    std::array<float, most> inMix = [] { std::array<float, most> all {}; all.fill (1.0f); return all; }();
};
} // namespace omega
