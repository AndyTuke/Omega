#pragma once

#include "Audio/Effects/Chorus.h"
#include "Audio/Effects/Flanger.h"
#include "Audio/Effects/Phaser.h"
#include "Audio/Effects/StereoDelay.h"
#include "Audio/SwitchFade.h"

namespace omega
{
// Chorus, flanger, phaser or a short echo, one at a time. A new type fades the old one out, starts clean and fades in;
// so does the sound going into it, or a note already playing would come out of its delay with a hard edge.
// Gives only its wet sound. The idea is mu-core's EffectSlot (mu 74f40827).
class ModulationEffect
{
public:
    enum Type { chorus, flanger, phaser, echo, numTypes };

    struct Settings
    {
        int type = chorus;
        float rate = 0.5f;     // Hz
        float depth = 0.5f;    // 0 to 1
        float feedback = 0.0f; // -1 to 1; the phaser and the echo take below 0 as 0
        float spread = 0.5f;   // 0 to 1
        int voices = 2;        // chorus
        int stages = 6;        // phaser
        float timeMs = 250.0f; // echo
    };

    // Where a type sounds like its name. The window gives these to the parameters when someone picks the type.
    static Settings startingSettings (int type) noexcept
    {
        switch (type)
        {
            case flanger: return { flanger, 0.25f, 0.7f, 0.5f };
            case phaser: return { phaser, 0.5f, 0.7f, 0.5f };
            case echo: return { echo, 0.5f, 0.5f, 0.3f, 0.0f };
            default: return { chorus, 0.5f, 0.5f, 0.0f, 0.5f };
        }
    }

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        theChorus.prepare (sampleRate);
        theFlanger.prepare (sampleRate);
        thePhaser.prepare (sampleRate);
        theEcho.prepare (sampleRate, 0.5);
        fade.prepare (sampleRate, 0.01);
        entry.prepare (sampleRate, 0.01);
        started = false;
    }

    void reset() noexcept
    {
        theChorus.reset();
        theFlanger.reset();
        thePhaser.reset();
        theEcho.reset();
        started = false;
    }

    void set (const Settings& s) noexcept
    {
        wanted = std::clamp (s.type, 0, numTypes - 1); // a spare number is the last type there is
        if (! std::exchange (started, true))
        {
            active = wanted;
            fade.prepare (sampleRate, 0.01);
        }
        theChorus.set ({ std::min (s.rate, 8.0f), s.depth, s.voices, s.spread });
        theFlanger.set ({ s.rate, s.depth, s.feedback });
        thePhaser.set ({ std::min (s.rate, 8.0f), s.depth, s.stages, s.feedback });
        theEcho.set ({ s.timeMs, std::max (0.0f, s.feedback), s.spread });
        settings = s;
    }

    int longestGap() const noexcept { return active == echo ? theEcho.longestGap() : (int) (0.07 * sampleRate); }

    void process (float* left, float* right, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float level = fade.next (active == wanted);
            const float in = entry.next (true);
            float l = left[i] * in, r = right[i] * in;
            switch (active)
            {
                case chorus: theChorus.tick (l, r); break;
                case flanger: theFlanger.tick (l, r); break;
                case phaser: thePhaser.tick (l, r); break;
                default: theEcho.tick (l, r); break;
            }
            left[i] = l * level;
            right[i] = r * level;
            if (active != wanted && fade.isOff())
                begin (wanted);
        }
    }

private:
    void begin (int type) noexcept
    {
        active = type;
        entry.startFromOff();
        switch (type)
        {
            case chorus: theChorus.reset(); break;
            case flanger: theFlanger.reset(); break;
            case phaser: thePhaser.reset(); break;
            default: theEcho.reset(); break;
        }
        set (settings); // the clean one takes its settings at once
    }

    Chorus theChorus;
    Flanger theFlanger;
    Phaser thePhaser;
    StereoDelay theEcho;
    SwitchFade fade, entry; // the sound coming out, and going in
    Settings settings;
    double sampleRate = 48000.0;
    int active = chorus, wanted = chorus;
    bool started = false;
};
} // namespace omega
