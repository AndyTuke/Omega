#pragma once

#include <Audio/TankReverb.h>
#include <Modulation/EdgeDetector.h>

#include <algorithm>
#include <cmath>

namespace omega::volcamodular
{
// A short pulse at a socket.
class Pulse
{
public:
    void prepare (double sampleRate) noexcept { length = (int) (0.001 * sampleRate); left = 0; }
    void fire() noexcept { left = length; }
    float next() noexcept { return left > 0 && left-- > 0 ? 5.0f : 0.0f; }

private:
    int length = 96, left = 0;
};

// Attack, hold and release: up while its gate begins, there until it ends, and down again. It always goes on from where it is.
class AttackHoldRelease
{
public:
    void prepare (double rate) noexcept { sampleRate = rate; level = 0.0f; isDown = true; }
    // True on the sample it comes down to nothing.
    bool next (bool gate, double attackTime, double releaseTime) noexcept
    {
        if (gate)
        {
            level = std::min (1.0f, level + (float) (1.0 / (attackTime * sampleRate)));
            isDown = false;
            return false;
        }
        if (isDown)
            return false;
        // An exponential fall aimed a little below nothing, so that it gets there in its time.
        level += (float) (-3.045 / (releaseTime * sampleRate)) * (level + 0.05f);
        if (level > 0.0f)
            return false;
        level = 0.0f;
        return isDown = true;
    }
    float get() const noexcept { return level; }

private:
    double sampleRate = 96000.0;
    float level = 0.0f;
    bool isDown = true;
};

// Up and down once for every trigger; a new one turns it upwards from where it is.
class RiseFall
{
public:
    void prepare (double rate) noexcept { sampleRate = rate; place = 0.0f; way = 0; }
    void trigger() noexcept { way = 1; }
    // True on the sample its cycle ends.
    bool next (double seconds, float share) noexcept
    {
        if (way > 0)
        {
            place += (float) (1.0 / (seconds * share * sampleRate));
            if (place >= 1.0f)
            {
                place = 1.0f;
                way = -1;
            }
        }
        else if (way < 0)
        {
            place -= (float) (1.0 / (seconds * (1.0f - share) * sampleRate));
            if (place <= 0.0f)
            {
                place = 0.0f;
                way = 0;
                return true;
            }
        }
        return false;
    }
    float get() const noexcept { return place * (0.4f + 0.6f * place); }

private:
    double sampleRate = 96000.0;
    float place = 0.0f;
    int way = 0;
};

// Takes a voltage at every trigger and keeps it, and glides to it at the other socket. The glide takes about as long as the
// triggers are apart, so it is always on its way and nearly always arrives.
class Woggle
{
public:
    void prepare (double rate) noexcept
    {
        sampleRate = rate;
        held = smooth = 0.0f;
        since = (int) (0.25 * rate);
        glide = 0.0f;
        pink = {};
        edge.reset();
    }
    void next (float in, float triggerVolts) noexcept
    {
        since = std::min (since + 1, (int) (4.0 * sampleRate));
        if (edge.process (triggerVolts))
        {
            held = in;
            glide = (float) (1.0 - std::exp (-3.0 / (double) std::max (since, 48)));
            since = 0;
        }
        smooth += glide * (held - smooth);
    }
    float stepped() const noexcept { return held; }
    float smoothed() const noexcept { return smooth; }

    // Noise with as much in every octave, from white noise through three small filters (Paul Kellet's economy filter), in volts.
    float noise (float white) noexcept
    {
        pink[0] = 0.99765f * pink[0] + 0.0990460f * white;
        pink[1] = 0.96300f * pink[1] + 0.2965164f * white;
        pink[2] = 0.57000f * pink[2] + 1.0526913f * white;
        return 5.0f * std::tanh (0.55f * (pink[0] + pink[1] + pink[2] + 0.1848f * white));
    }

private:
    double sampleRate = 96000.0;
    std::array<float, 3> pink {};
    EdgeDetector edge;
    float held = 0.0f, smooth = 0.0f, glide = 0.0f;
    int since = 0;
};

// The digital room behind SPACE OUT, at a rate of its own.
class SpaceOut
{
public:
    void prepare (double sampleRate)
    {
        step = roomRate / sampleRate;
        place = 0.0;
        sum = before = now = 0.0f;
        count = 0;
        tank.prepare();
    }
    float next (float in) noexcept
    {
        sum += in;
        ++count;
        place += step;
        if (place >= 1.0)
        {
            place -= 1.0;
            const auto heard = tank.next (sum / (float) count);
            before = now;
            now = 0.7f * (heard.left + heard.right);
            sum = 0.0f;
            count = 0;
        }
        return before + (float) place * (now - before);
    }

private:
    static constexpr double roomRate = 24000.0; // slower than the tank was made for: a bigger, darker room
    TankReverb tank;
    double step = 0.25, place = 0.0;
    float sum = 0.0f, before = 0.0f, now = 0.0f;
    int count = 0;
};
} // namespace omega::volcamodular
