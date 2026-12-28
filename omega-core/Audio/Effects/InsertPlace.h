#pragma once

#include "Audio/Effects/InsertTypes.h"
#include "Audio/SwitchFade.h"

#include <array>
#include <memory>

namespace omega
{
// A place an insert effect goes: any type, on or off. A change of type, or ON, fades the old effect out over the untouched
// sound and the new one in, and so does the sound going into it (it starts empty). With nothing on, it does nothing at all.
class InsertPlace
{
public:
    // Makes one of every type, so that changing it later asks for no memory. mainOutput: the types that delay the sound too.
    void prepare (double sampleRate, bool mainOutput)
    {
        for (int t = 1; t < numInsertTypes; ++t)
            if (mainOutput || ! insertType (t).mainOnly)
            {
                if (effects[(size_t) t] == nullptr)
                    effects[(size_t) t] = makeInsert (t);
                effects[(size_t) t]->prepare (sampleRate);
            }
        fade.prepare (sampleRate, 0.01);
        entry.prepare (sampleRate, 0.01);
        started = false;
        active = 0;
    }

    // Once per block: the type's number, whether it is on, and the knobs' places from 0 to 1.
    void set (int type, bool on, const InsertEffect::Knobs& places) noexcept
    {
        wanted = on && type > 0 && type < numInsertTypes && effects[(size_t) type] != nullptr ? type : 0;
        if (! started)
        {
            active = wanted;
            if (active > 0)
                effects[(size_t) active]->reset();
        }
        knobs = places;
        if (active == wanted)
            giveKnobs();
    }

    bool isIdle() const noexcept { return active == 0 && wanted == 0; }

    void process (float* left, float* right, int numSamples) noexcept
    {
        while (numSamples > 0)
        {
            if (active != wanted && (active == 0 || fade.isOff()))
            {
                active = wanted;
                if (active > 0)
                {
                    effects[(size_t) active]->reset();
                    giveKnobs();
                }
                fade.startFromOff();
                entry.startFromOff();
            }
            started = true;
            if (active == 0)
                return;

            const int n = std::min (numSamples, piece);
            float dryLeft[piece], dryRight[piece];
            bool sound = true;
            for (int i = 0; i < n; ++i)
            {
                // One bad number would stay in a filter for good.
                if (! std::isfinite (left[i]) || ! std::isfinite (right[i]))
                    left[i] = right[i] = 0.0f;
                dryLeft[i] = left[i];
                dryRight[i] = right[i];
                const float in = entry.next (true);
                left[i] *= in;
                right[i] *= in;
            }
            effects[(size_t) active]->process (left, right, n);
            for (int i = 0; i < n; ++i)
                sound = sound && std::isfinite (left[i]) && std::isfinite (right[i]);
            if (! sound)
            {
                effects[(size_t) active]->reset();
                giveKnobs();
                std::copy (dryLeft, dryLeft + n, left);
                std::copy (dryRight, dryRight + n, right);
            }
            for (int i = 0; i < n; ++i)
                if (const float wet = fade.next (active == wanted); wet < 1.0f)
                {
                    left[i] = dryLeft[i] + wet * (left[i] - dryLeft[i]);
                    right[i] = dryRight[i] + wet * (right[i] - dryRight[i]);
                }
            left += n;
            right += n;
            numSamples -= n;
        }
    }

private:
    void giveKnobs() noexcept
    {
        if (active == 0)
            return;
        InsertEffect::Knobs values {};
        for (size_t k = 0; k < values.size(); ++k)
            if (const auto& knob = insertType (active).knobs[k]; knob.label != nullptr)
                values[k] = knob.valueAt (knobs[k]);
        effects[(size_t) active]->set (values);
    }

    static constexpr int piece = 64;
    std::array<std::unique_ptr<InsertEffect>, numInsertTypes> effects;
    InsertEffect::Knobs knobs {};
    SwitchFade fade, entry;
    int active = 0, wanted = 0;
    bool started = false;
};
} // namespace omega
