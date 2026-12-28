#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// The Moog transistor ladder: four cascaded one-pole stages with a feedback path from the last
// stage back to the input, each stage softly saturating (Huovilainen, "Non-linear digital
// implementation of the Moog ladder filter", DAFx-04). This is the "fat Moog" low-pass the
// Mother-32, DFAM and Subharmonicon all share: 24 dB per octave, and resonance that thins the low
// end as it rises, because the feedback subtracts the input.
//
// Run it at the engine's oversampled rate. Resonance 0 is none; 1 is the threshold of
// self-oscillation, past it the filter rings as a sine, held in check by the stage saturation.
// Cutoff in hertz; set it as often as you like (per sample is fine).
class LadderFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        setCutoff (cutoffHz);
        reset();
    }

    void reset() noexcept
    {
        stage.fill (0.0);
        stageTanh.fill (0.0);
        delayed = 0.0;
        lastOutput = 0.0;
    }

    void setCutoff (double hz) noexcept
    {
        // No higher than we hear: past that the fit below goes wrong, sooner at a low rate, and the whole sound got louder.
        cutoffHz = std::clamp (hz, 5.0, std::min (highestCutoff, sampleRate * 0.4));
        const double wc = 2.0 * 3.141592653589793 * cutoffHz / sampleRate;

        // Fitted polynomials from the paper: the stage coefficient that gives the wanted cutoff,
        // and the feedback gain that puts self-oscillation at resonance 1 for that cutoff.
        g = 0.9892 * wc - 0.4342 * wc * wc + 0.1381 * wc * wc * wc - 0.0202 * wc * wc * wc * wc;
        feedbackScale = 1.0029 + 0.0526 * wc - 0.0926 * wc * wc + 0.0218 * wc * wc * wc;

        // Above a fifth of the sample rate the paper's fit gives too much feedback and the filter
        // would ring, beyond hearing, at everyday resonance; this measured fit brings the edge back to 1.
        constexpr double fitLimit = 1.244;
        if (wc > fitLimit)
        {
            const double past = wc - fitLimit;
            feedbackScale /= 1.0 + 0.742 * past + 0.808 * past * past;
        }

        // Each stage lets a little of the highest sound through, so what the high-pass takes away from it is made up for,
        // or its top would be several dB too quiet at an ordinary rate. With a limit: above some 5 kHz a loud sound's distortion,
        // which does not cancel in the sum of the stages, would grow with it.
        const double kept = std::max (0.85, (1.0 - g) / (1.0 - 0.5 * g));
        highPassGain = 1.0 / (kept * kept * kept * kept);
    }

    // 0 to about 1.1; 1 is the edge of self-oscillation.
    void setResonance (float amount) noexcept { resonance = std::clamp ((double) amount, 0.0, 1.2); }

    // How hard the input drives the stages: 1 is the nominal level (a full-scale signal is +/-1).
    void setDrive (float amount) noexcept { drive = std::max (0.1, (double) amount); }

    // Low-pass is the fourth stage. High-pass is the matching 24 dB/octave response made from the
    // stage taps (it carries the resonance feedback too, so turning resonance up in high-pass
    // brings the low end back, as on the originals).
    float process (float in) noexcept
    {
        const double x = (double) in * drive;

        // Feedback from the last stage, averaged with the sample before to stand in for the
        // half-sample delay the loop would otherwise lack.
        const double feedback = 4.0 * resonance * feedbackScale * 0.5 * (stage[3] + delayed);
        delayed = stage[3];

        const double driven = std::tanh (x - feedback);
        stage[0] += g * (driven - stageTanh[0]);
        stageTanh[0] = std::tanh (stage[0]);
        for (size_t i = 1; i < 4; ++i)
        {
            stage[i] += g * (stageTanh[i - 1] - stageTanh[i]);
            stageTanh[i] = std::tanh (stage[i]);
        }

        lastOutput = stage[3];
        tapIn = driven;
        return (float) (lastOutput / drive);
    }

    // The high-pass of the last sample processed (call after process()).
    float highPass() const noexcept
    {
        const double hp = tapIn - 4.0 * stage[0] + 6.0 * stage[1] - 4.0 * stage[2] + stage[3];
        return (float) (hp * highPassGain / drive);
    }

private:
    static constexpr double highestCutoff = 20000.0;
    double sampleRate = 48000.0, cutoffHz = 1000.0;
    double g = 0.1, feedbackScale = 1.0, resonance = 0.0, drive = 1.0, highPassGain = 1.0;
    std::array<double, 4> stage {}, stageTanh {};
    double delayed = 0.0, lastOutput = 0.0, tapIn = 0.0;
};
} // namespace omega
