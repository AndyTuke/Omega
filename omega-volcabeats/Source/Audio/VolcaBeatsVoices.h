#pragma once

#include <Audio/DrumCircuit.h>
#include <Audio/Noise.h>
#include <Audio/Saturation.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SteppedSample.h>
#include <Audio/StruckCapacitor.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::volcabeats
{
// A circuit that rings like a drum's skin when it is knocked, whose note and length may change while it rings. A hit adds to
// what still sounds, as in the circuit, so nothing is cut off.
class Skin
{
public:
    void prepare (double newSampleRate) noexcept
    {
        perSecond = (float) newSampleRate;
        x = y = strength = 0.0f;
        left = 0;
    }
    void hit (float newStrength, float hz) noexcept
    {
        strength = newStrength;
        length = left = std::max (2, (int) (std::min (0.003f, 0.3f / hz) * perSecond));
    }
    float next (float hz, float seconds) noexcept
    {
        float push = 0.0f;
        if (left > 0)
        {
            push = strength * (1.0f - std::cos (6.2831853f * (float) left / (float) length)) / (float) length;
            --left;
        }
        else if (std::fabs (x) + std::fabs (y) < 1.0e-7f)
            return x = y = 0.0f;
        const float half = 3.1415927f * hz / perSecond, turn = 2.0f * (half - half * half * half / 6.0f), over = std::max (0.0f, x * x + y * y - 1.0f);
        const float keep = 1.0f - 1.0f / (seconds * perSecond) - std::min (0.05f, over * 250.0f / perSecond); // it cannot swing much further than one hit takes it
        x = keep * x - turn * y + push;
        y = keep * y + turn * x;
        return y;
    }

private:
    float perSecond = 96000.0f, x = 0.0f, y = 0.0f, strength = 0.0f;
    int length = 2, left = 0;
};

// Something that starts at 1 with a hit and falls away: how far a skin is still stretched.
struct Falling
{
    float level = 0.0f, half = 0.0f, now = 0.0f, keep = 0.999f, rise = 0.02f;
    void prepare (double sampleRate, double seconds) noexcept
    {
        keep = (float) std::exp (-1.0 / (seconds * sampleRate));
        rise = (float) (1.0 - std::exp (-1.0 / (0.0007 * sampleRate))); // at once, it would be a corner in a skin still sounding
        level = half = now = 0.0f;
    }
    void hit (float strength = 1.0f) noexcept { level = std::max (level, strength); }
    float next() noexcept
    {
        level *= keep;
        half += rise * (level - half); // twice, or its beginning would be the corner
        return now += rise * (half - now);
    }
};

class KickVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        skin.prepare (sampleRate);
        beater.prepare (sampleRate);
        bend.prepare (sampleRate, 0.006);
    }
    void hit (float strength, float pitch) noexcept
    {
        skin.hit (strength, hzOf (pitch));
        beater.hit (strength, 1500.0f);
        bend.hit();
    }
    float next (float click, float pitch, float decay) noexcept
    {
        const float body = skin.next (hzOf (pitch) * (1.0f + 1.1f * bend.next()), 0.04f * std::pow (22.0f, decay));
        return softClip (1.1f * body, 0.7f) + 0.9f * click * click * beater.next (1500.0f, 0.0011f);
    }

private:
    static float hzOf (float pitch) noexcept { return 38.0f * std::exp2 (1.6f * pitch); }
    Skin skin, beater;
    Falling bend;
};

class SnareVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        for (auto& s : skins)
            s.prepare (sampleRate);
        wires.prepare (sampleRate, 0.0006);
        wires.setTimeConstant (0.062);
        thin.prepare (sampleRate);
        thin.setCutoff (1300.0);
        top.prepare (sampleRate, 9500.0);
        bend.prepare (sampleRate, 0.008);
    }
    void hit (float strength, float pitch) noexcept
    {
        skins[0].hit (strength, hzOf (pitch));
        skins[1].hit (0.45f * strength, 1.83f * hzOf (pitch));
        wires.hit (strength);
        bend.hit();
    }
    float next (float noise, float snappy, float pitch, float decay) noexcept
    {
        const float hz = hzOf (pitch) * (1.0f + 0.3f * bend.next()), seconds = 0.014f * std::pow (10.0f, decay);
        const float skin = skins[0].next (hz, seconds) + skins[1].next (1.83f * hz, 0.6f * seconds);
        const float hiss = top.low (thin.process (noise * wires.next()).high);
        return 0.75f * skin + 1.25f * snappy * hiss;
    }

private:
    static float hzOf (float pitch) noexcept { return 130.0f * std::exp2 (1.3f * pitch); }
    std::array<Skin, 2> skins;
    StruckCapacitor wires;
    StateVariableFilter thin;
    circuit::OnePole top;
    Falling bend;
};

class TomVoice
{
public:
    explicit TomVoice (float lowestHz) : lowest (lowestHz) {}
    void prepare (double sampleRate) noexcept
    {
        skin.prepare (sampleRate);
        bend.prepare (sampleRate, 0.045);
    }
    void hit (float strength, float pitch) noexcept
    {
        skin.hit (strength, hzOf (pitch));
        bend.hit (strength);
    }
    float next (float pitch, float decay) noexcept { return skin.next (hzOf (pitch) * (1.0f + 0.22f * bend.next()), 0.045f * std::pow (12.0f, decay)); }

private:
    float hzOf (float pitch) const noexcept { return lowest * std::exp2 (1.7f * pitch); }
    float lowest;
    Skin skin;
    Falling bend;
};

// Both hi-hats share one source: noise and six square waves, read by a clock and held until its next tick. GRAIN is that
// clock: slow, the steps themselves are heard, rough and scratchy. Each hat opens it in its own time, and a closed one shuts
// the open one.
class HatsVoice
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        for (auto* e : { &closed, &open })
            e->prepare (sampleRate, 0.0004);
        thin.prepare (sampleRate);
        thin.setCutoff (6200.0);
        thin.setResonance (0.45f);
        tick = 0.0f;
        now = 0.0f;
        shut = true;
        noise.setSeed (0x5EED0A7u);
    }
    void hitClosed (float strength) noexcept
    {
        closed.hit (strength);
        shut = true;
    }
    void hitOpen (float strength) noexcept
    {
        open.hit (strength);
        shut = false;
    }
    struct Both { float closed, open; };
    Both next (float closedDecay, float openDecay, float grain) noexcept
    {
        // The held steps, each blended in over the sample it falls in.
        const float perSample = std::min (1.0f, clockHz (grain) / (float) sampleRate), before = now;
        float out = now;
        if ((tick += perSample) >= 1.0f)
        {
            tick -= 1.0f;
            now = read (1.0f / clockHz (grain));
            const float since = tick / perSample;
            out = before + since * (now - before);
        }
        const float bright = (1.0f + 2.2f * (1.0f - grain) * (1.0f - grain)) * thin.process (out).high; // fewer steps are softer
        closed.setTimeConstant (0.007 * std::pow (13.0, (double) closedDecay));
        open.setTimeConstant (shut ? 0.004 : 0.03 * std::pow (22.0, (double) openDecay));
        return { bright * closed.next(), bright * open.next() };
    }

private:
    static float clockHz (float grain) noexcept { return 2600.0f * std::pow (17.0f, grain); }
    float read (float seconds) noexcept
    {
        static constexpr std::array<float, 6> hz { 2053.0f, 3044.0f, 3696.0f, 5227.0f, 5401.0f, 8003.0f };
        float sum = 0.0f;
        for (std::size_t i = 0; i < hz.size(); ++i)
        {
            phases[i] += hz[i] * seconds;
            phases[i] -= std::floor (phases[i]);
            sum += phases[i] < 0.5f ? 1.0f : -1.0f;
        }
        return 0.17f * sum + 0.55f * noise.next();
    }

    double sampleRate = 96000.0;
    StruckCapacitor closed, open;
    StateVariableFilter thin;
    WhiteNoise noise;
    std::array<float, 6> phases {};
    float tick = 0.0f, now = 0.0f;
    bool shut = true;
};

// A recording whose clock SPEED turns: slower is lower and rougher at once.
class RecordedVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        player.prepare (sampleRate);
        tail.prepare (sampleRate);
        last = level = 0.0f;
    }
    void hit (std::span<const std::uint8_t> recording, float strength) noexcept
    {
        tail.cut (last);
        player.start (recording);
        level = strength;
    }
    float next (float speedNow) noexcept
    {
        const float now = level * player.next (recordedAt * speedNow);
        tail.watch (now);
        return last = now + tail.next();
    }
    static constexpr double recordedAt = 31250.0;

private:
    SteppedSample player;
    CutTail tail;
    float last = 0.0f, level = 0.0f;
};
} // namespace omega::volcabeats
