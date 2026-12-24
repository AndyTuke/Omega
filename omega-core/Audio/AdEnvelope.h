#pragma once

#include "CornerRounder.h"

#include <algorithm>
#include <cmath>

namespace omega
{
// An attack-decay envelope with the extras the three Moog semi-modulars need:
//   - a trigger runs attack then decay; a gate runs attack, holds at the peak while it lasts, then decays
//   - "held" forces the envelope open (attack, then hold) until released
//   - optionally a trigger that arrives during the attack is ignored (the Subharmonicon's envelopes)
// The attack charges like a capacitor aimed above full level, so it is quick at first and ends
// crisply; the decay falls exponentially, its time being how long the level takes to fall 40 dB
// (to 1%). Output is 0 up to the peak given with the trigger (at most 1), its corners rounded so that
// a note started over a sounding one does not click.
class AdEnvelope
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        rounder.prepare (sampleRate);
        setAttackSeconds (attackSeconds);
        setDecaySeconds (decaySeconds);
        reset();
    }

    void reset() noexcept { level = 0.0f; peak = 1.0f; stage = Stage::idle; gateHeld = false; forcedOpen = false; rounder.reset(); }

    void setRounded (bool rounded) noexcept { rounder.setOn (rounded); }

    void setAttackSeconds (double seconds) noexcept
    {
        attackSeconds = std::max (seconds, 0.0003);
        // Aiming at 1.2 and stopping at 1 makes the rise take attackSeconds to reach full level.
        attackCoefficient = (float) (1.0 - std::exp (-std::log (1.0 / (1.0 - 1.0 / overshoot)) / (attackSeconds * sampleRate)));
    }

    void setDecaySeconds (double seconds) noexcept
    {
        decaySeconds = std::max (seconds, 0.001);
        decayCoefficient = (float) std::exp (-4.605170185988091 / (decaySeconds * sampleRate));
    }

    void setIgnoreTriggersDuringAttack (bool ignore) noexcept { ignoreDuringAttack = ignore; }

    // Starts attack then decay. Retriggering mid-decay moves from the current level, up or down.
    void trigger (float newPeak = 1.0f) noexcept
    {
        if (ignoreDuringAttack && stage == Stage::attack)
            return;
        peak = std::clamp (newPeak, 0.0f, 1.0f);
        gateHeld = false;
        startAttack();
    }

    // A gate going high: attack, then hold. gateOff() starts the decay.
    void gateOn (float newPeak = 1.0f) noexcept
    {
        if (ignoreDuringAttack && stage == Stage::attack)
        {
            gateHeld = true;
            return;
        }
        peak = std::clamp (newPeak, 0.0f, 1.0f);
        gateHeld = true;
        startAttack();
    }

    void gateOff() noexcept { gateHeld = false; }

    // Open and stay open (the HELD setting); false lets it decay.
    void setHeld (bool held) noexcept
    {
        if (held && ! forcedOpen)
        {
            peak = 1.0f;
            startAttack();
        }
        forcedOpen = held;
    }

    float next() noexcept
    {
        advance();
        return rounder.process (level);
    }

    float getLevel() const noexcept { return rounder.get (level); }
    bool isAttacking() const noexcept { return stage == Stage::attack; }
    bool isActive() const noexcept { return stage != Stage::idle; }

private:
    enum class Stage { idle, attack, hold, decay };
    static constexpr float overshoot = 1.2f;

    void advance() noexcept
    {
        switch (stage)
        {
            case Stage::idle:
                break;

            case Stage::attack:
                if (level != peak)
                    level += attackCoefficient * (attackTarget - level);
                if (falling ? level <= peak : level >= peak)
                {
                    level = peak;
                    // Let the rounded level arrive first, or a very short decay would never reach its peak.
                    if (std::fabs (rounder.get (level) - peak) > 0.05f * peak)
                        break;
                    stage = (gateHeld || forcedOpen) ? Stage::hold : Stage::decay;
                }
                break;

            case Stage::hold:
                if (! gateHeld && ! forcedOpen)
                    stage = Stage::decay;
                break;

            case Stage::decay:
                if (gateHeld || forcedOpen)
                {
                    startAttack(); // a gate that returned during the decay opens it again
                    break;
                }
                level *= decayCoefficient;
                if (level < 1.0e-5f)
                {
                    level = 0.0f;
                    stage = Stage::idle;
                }
                break;
        }
    }

    // A weaker hit can arrive while the level is still above its peak: the attack then glides down to
    // it, aimed the same way past the peak, as dropping there at once would click.
    void startAttack() noexcept
    {
        falling = level > peak;
        attackTarget = falling ? peak - (overshoot - 1.0f) * (level - peak) : peak * overshoot;
        stage = Stage::attack;
    }

    CornerRounder rounder;
    double sampleRate = 44100.0, attackSeconds = 0.005, decaySeconds = 0.3;
    float level = 0.0f, peak = 1.0f, attackTarget = overshoot, attackCoefficient = 0.01f, decayCoefficient = 0.999f;
    Stage stage = Stage::idle;
    bool gateHeld = false, forcedOpen = false, ignoreDuringAttack = false, falling = false;
};
} // namespace omega
