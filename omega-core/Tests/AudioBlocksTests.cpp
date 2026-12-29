// Unit tests for the shared audio building blocks. Each block is checked by measuring what it
// actually produces. Plain executable, run by CTest.

#include <Audio/AntiderivativeShaper.h>
#include <Audio/AdEnvelope.h>
#include <Audio/ControlMaps.h>
#include <Audio/Drift.h>
#include <Audio/DcBlocker.h>
#include "RetriggerClick.h"
#include <Audio/LadderFilter.h>
#include <Audio/RingingLadder.h>
#include <Audio/SteppedSample.h>
#include <Audio/SwitchFade.h>
#include <Audio/SubDivider.h>
#include <Audio/Envelope.h>
#include <Audio/MuLaw.h>
#include <Audio/Noise.h>
#include <Audio/DrumCircuit.h>
#include <Audio/Oscillator.h>
#include <Audio/Pitch.h>
#include <Audio/RateConverter.h>
#include <Audio/Saturation.h>
#include <Audio/Smoother.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/Vca.h>
#include <Audio/Wavefolder.h>

#include "TestSupport.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
int failures = 0;
constexpr double sr = 48000.0;

bool near (double a, double b, double tolerance) { return std::fabs (a - b) <= tolerance; }

// Gain of a filter output for a sine at the given frequency, measured after it settles.
template <typename Process>
double gainAt (double hz, Process&& process)
{
    double sumIn = 0.0, sumOut = 0.0;
    const int total = 48000;
    for (int i = 0; i < total; ++i)
    {
        const float in = (float) std::sin (6.283185307179586 * hz * i / sr);
        const float out = process (in);
        if (i >= total / 2)
        {
            sumIn += (double) in * in;
            sumOut += (double) out * out;
        }
    }
    return std::sqrt (sumOut / sumIn);
}

double toDb (double ratio) { return 20.0 * std::log10 (ratio); }

// --- Pitch ---

void pitchHelpers()
{
    CHECK (near (omega::frequencyFromOctaves (100.0, 1.0), 200.0, 1.0e-9));
    CHECK (near (omega::frequencyFromOctaves (100.0, -1.0), 50.0, 1.0e-9));
    CHECK (near (omega::octavesFromMidiNote (69.0), 0.0, 1.0e-12));
    CHECK (near (omega::octavesFromMidiNote (81.0), 1.0, 1.0e-12));
}

// --- Oscillator ---

int risingZeroCrossings (omega::Oscillator& osc, omega::Waveform wave, int samples)
{
    int crossings = 0;
    float previous = osc.next (wave);
    for (int i = 1; i < samples; ++i)
    {
        const float v = osc.next (wave);
        if (previous < 0.0f && v >= 0.0f)
            ++crossings;
        previous = v;
    }
    return crossings;
}

void oscillatorRunsAtItsFrequency()
{
    for (auto wave : { omega::Waveform::sine, omega::Waveform::triangle, omega::Waveform::saw, omega::Waveform::pulse })
    {
        omega::Oscillator osc;
        osc.prepare (sr);
        osc.setFrequency (1000.0);
        const int crossings = risingZeroCrossings (osc, wave, 48000);
        CHECK (crossings >= 999 && crossings <= 1001);
    }
}

void oscillatorShapesStayInRange()
{
    for (auto wave : { omega::Waveform::sine, omega::Waveform::triangle, omega::Waveform::saw, omega::Waveform::pulse })
    {
        omega::Oscillator osc;
        osc.prepare (sr);
        osc.setFrequency (3137.0);
        float peak = 0.0f;
        for (int i = 0; i < 48000; ++i)
            peak = std::max (peak, std::fabs (osc.next (wave)));
        CHECK (peak > 0.8f);  // a band-limited saw rounds its corner a little
        CHECK (peak < 1.2f);  // and may overshoot a little at the steps
    }
}

void pulseWidthSetsTheDutyCycle()
{
    omega::Oscillator osc;
    osc.prepare (sr);
    osc.setFrequency (100.0);
    osc.setPulseWidth (0.25f);
    int high = 0;
    for (int i = 0; i < 48000; ++i)
        if (osc.next (omega::Waveform::pulse) > 0.0f)
            ++high;
    CHECK (near ((double) high / 48000.0, 0.25, 0.01));
}

void phaseModulationShiftsThePhaseButNotThePitch()
{
    omega::Oscillator osc;
    osc.prepare (sr);
    osc.setFrequency (1000.0);
    CHECK (near (osc.next (omega::Waveform::sine, 0.25f), 1.0, 1.0e-6)); // quarter cycle ahead

    // A steady modulation offset leaves the pitch alone.
    omega::Oscillator shifted;
    shifted.prepare (sr);
    shifted.setFrequency (1000.0);
    int crossings = 0;
    float previous = shifted.next (omega::Waveform::sine, 0.3f);
    for (int i = 1; i < 48000; ++i)
    {
        const float v = shifted.next (omega::Waveform::sine, 0.3f);
        if (previous < 0.0f && v >= 0.0f)
            ++crossings;
        previous = v;
    }
    CHECK (crossings >= 999 && crossings <= 1001);
}

void hardSyncRestartsTheCycle()
{
    omega::Oscillator osc;
    osc.prepare (sr);
    osc.setFrequency (1000.0);
    for (int i = 0; i < 17; ++i)
        osc.next (omega::Waveform::sine);
    CHECK (osc.getPhase() > 0.0);
    osc.syncReset();
    CHECK (osc.getPhase() == 0.0);
}

// --- Noise ---

void whiteNoiseIsZeroMeanBoundedAndRepeatable()
{
    omega::WhiteNoise a (123), b (123);
    double sum = 0.0;
    float peak = 0.0f;
    bool same = true;
    for (int i = 0; i < 100000; ++i)
    {
        const float x = a.next();
        sum += x;
        peak = std::max (peak, std::fabs (x));
        same = same && (x == b.next());
    }
    CHECK (near (sum / 100000.0, 0.0, 0.02));
    CHECK (peak <= 1.0f);
    CHECK (peak > 0.99f);
    CHECK (same);
}

// The share of a noise signal's energy that lies below about 300 Hz.
double lowShareOf (float tone)
{
    omega::ToneNoise noise;
    noise.prepare (sr);
    noise.setTone (tone);
    const float smoothing = (float) (1.0 - std::exp (-6.283185307179586 * 300.0 / sr));
    float low = 0.0f;
    double lowEnergy = 0.0, energy = 0.0;
    for (int i = 0; i < 200000; ++i)
    {
        const float x = noise.next();
        low += smoothing * (x - low);
        lowEnergy += (double) low * low;
        energy += (double) x * x;
    }
    return lowEnergy / energy;
}

void noiseToneMovesFromDarkToBright()
{
    const double dark = lowShareOf (0.0f), white = lowShareOf (0.5f), bright = lowShareOf (1.0f);
    CHECK (dark > white * 2.0);
    CHECK (bright < white * 0.5);
}

// --- Envelope ---

void envelopeDecaysFortyDecibelsInItsDecayTime()
{
    omega::DecayEnvelope env;
    env.prepare (sr);
    env.setRounded (false);
    env.setDecaySeconds (0.1);
    env.trigger (1.0f);

    float v = 0.0f;
    int guard = 0;
    while (v < 0.9999f && guard++ < 1000) // run up to the peak
        v = env.next();
    CHECK (guard < 100);

    for (int i = 0; i < 4800; ++i) // 0.1 s after the peak
        v = env.next();
    CHECK (near (v, 0.01, 0.002));

    for (int i = 0; i < 480000; ++i)
        v = env.next();
    CHECK (v == 0.0f);
}

void envelopeVelocityScalesThePeak()
{
    omega::DecayEnvelope env;
    env.prepare (sr);
    env.setDecaySeconds (1.0);
    env.trigger (0.5f);
    float peak = 0.0f;
    for (int i = 0; i < 1000; ++i)
        peak = std::max (peak, env.next());
    CHECK (near (peak, 0.5, 0.02));
}

void envelopeRetriggerNeverJumps()
{
    omega::DecayEnvelope env;
    env.prepare (sr);
    env.setDecaySeconds (0.5);
    env.trigger (1.0f);
    for (int i = 0; i < 2000; ++i)
        env.next();

    float previous = env.getLevel(), largestStep = 0.0f;
    env.trigger (1.0f);
    for (int i = 0; i < 200; ++i)
    {
        const float v = env.next();
        largestStep = std::max (largestStep, std::fabs (v - previous));
        previous = v;
    }
    CHECK (largestStep < 0.1f);
}

// The biggest one-sample change after a full hit is followed, while it still rings, by a weak one.
template <typename Envelope>
float largestStepOnAWeakerHit (Envelope& env)
{
    env.trigger (1.0f);
    for (int i = 0; i < 4800; ++i)
        env.next();
    float previous = env.getLevel(), largestStep = 0.0f;
    CHECK (previous > 0.6f);
    env.trigger (0.3f);
    for (int i = 0; i < 480; ++i)
    {
        const float v = env.next();
        largestStep = std::max (largestStep, std::fabs (v - previous));
        previous = v;
    }
    CHECK (previous <= 0.3f); // it did come down to the weaker hit
    CHECK (previous > 0.25f);
    return largestStep;
}

void aWeakerRetriggerGlidesDown()
{
    omega::DecayEnvelope decay;
    decay.prepare (sr);
    decay.setDecaySeconds (2.0);
    CHECK (largestStepOnAWeakerHit (decay) < 0.1f);

    omega::AdEnvelope ad;
    ad.prepare (sr);
    ad.setAttackSeconds (0.001);
    ad.setDecaySeconds (2.0);
    CHECK (largestStepOnAWeakerHit (ad) < 0.1f);
}

// A low sine under each envelope, struck again while it sounds: rounding must take the click right
// down, and a very short hit must still reach its full level.
template <typename Envelope>
void checkRounding (const char* name)
{
    double click[2] = {};
    for (const bool rounded : { false, true })
    {
        Envelope env;
        env.prepare (sr);
        env.setRounded (rounded);
        env.setDecaySeconds (0.3);
        double phase = 0.0;
        click[rounded] = omega::tests::retriggerClickDb (
            sr, [&] { phase += 6.283185307179586 * 60.0 / sr; return env.next() * std::sin (phase); }, [&] { env.trigger(); });
    }
    std::printf ("%s retrigger click: plain %.1f dB, rounded %.1f dB\n", name, click[0], click[1]);
    CHECK (click[1] < -48.0);
    CHECK (click[1] < click[0] - 15.0);

    Envelope tick;
    tick.prepare (sr);
    tick.setDecaySeconds (0.005);
    tick.trigger();
    float peak = 0.0f;
    for (int i = 0; i < 2400; ++i)
        peak = std::max (peak, tick.next());
    CHECK (peak > 0.93f);
    for (int i = 0; i < 48000; ++i)
        tick.next();
    CHECK (tick.getLevel() == 0.0f);
}

void roundedEnvelopesDoNotClick()
{
    checkRounding<omega::DecayEnvelope> ("DecayEnvelope");
    checkRounding<omega::AdEnvelope> ("AdEnvelope");
}

// --- State-variable filter ---

void filterLowPassAndHighPassSplitTheSpectrum()
{
    omega::StateVariableFilter lp, hp;
    lp.prepare (sr);
    hp.prepare (sr);
    lp.setCutoff (1000.0);
    hp.setCutoff (1000.0);
    lp.setResonance (0.0f);
    hp.setResonance (0.0f);

    const double lpLow = toDb (gainAt (100.0, [&] (float x) { return lp.process (x).low; }));
    lp.reset();
    const double lpHigh = toDb (gainAt (8000.0, [&] (float x) { return lp.process (x).low; }));
    const double hpLow = toDb (gainAt (100.0, [&] (float x) { return hp.process (x).high; }));
    hp.reset();
    const double hpHigh = toDb (gainAt (8000.0, [&] (float x) { return hp.process (x).high; }));

    CHECK (near (lpLow, 0.0, 1.0));
    CHECK (lpHigh < -30.0);
    CHECK (hpLow < -30.0);
    CHECK (near (hpHigh, 0.0, 1.0));
}

void filterBandPassPeaksAtTheCutoff()
{
    omega::StateVariableFilter f;
    f.prepare (sr);
    f.setCutoff (1000.0);
    f.setResonance (0.5f);
    const double atCutoff = gainAt (1000.0, [&] (float x) { return f.process (x).band; });
    f.reset();
    const double below = gainAt (100.0, [&] (float x) { return f.process (x).band; });
    f.reset();
    const double above = gainAt (10000.0, [&] (float x) { return f.process (x).band; });
    CHECK (near (atCutoff, 1.0, 0.05));
    CHECK (below < atCutoff * 0.3);
    CHECK (above < atCutoff * 0.3);
}

void filterResonancePeaksWithoutThinningTheBass()
{
    omega::StateVariableFilter f;
    f.prepare (sr);
    f.setCutoff (2000.0);

    f.setResonance (0.0f);
    const double peakFlat = gainAt (2000.0, [&] (float x) { return f.process (x).low; });
    f.reset();
    const double bassFlat = gainAt (50.0, [&] (float x) { return f.process (x).low; });

    f.reset();
    f.setResonance (0.9f);
    const double peakRes = gainAt (2000.0, [&] (float x) { return f.process (x).low; });
    f.reset();
    const double bassRes = gainAt (50.0, [&] (float x) { return f.process (x).low; });

    CHECK (peakRes > peakFlat * 3.0);
    CHECK (near (toDb (bassRes / bassFlat), 0.0, 1.0));
}

void filterStaysStableUnderFastCutoffSweeps()
{
    omega::StateVariableFilter f;
    f.prepare (sr);
    f.setResonance (1.0f);
    omega::WhiteNoise noise (7);
    float peak = 0.0f;
    for (int i = 0; i < 96000; ++i)
    {
        f.setCutoff (20.0 + 15000.0 * (0.5 + 0.5 * std::sin (i * 0.01)));
        const auto out = f.process (noise.next());
        peak = std::max ({ peak, std::fabs (out.low), std::fabs (out.band), std::fabs (out.high) });
    }
    CHECK (std::isfinite (peak));
    CHECK (peak < 200.0f);
}

// --- Wavefolder ---

void wavefolderIsCleanAtUnityGain()
{
    omega::Wavefolder fold;
    fold.setGain (1.0f);
    for (float x = -1.0f; x <= 1.0f; x += 0.05f)
        CHECK (near (fold.process (x), x, 1.0e-5));
}

void wavefolderFoldsBackInsteadOfClipping()
{
    omega::Wavefolder fold;
    fold.setGain (2.0f);
    CHECK (near (fold.process (0.75f), 0.5, 1.0e-5));   // 1.5 folds back to 0.5
    CHECK (near (fold.process (1.0f), 0.0, 1.0e-5));    // 2.0 folds back to 0
    CHECK (near (fold.process (-0.75f), -0.5, 1.0e-5));

    fold.setGain (7.3f);
    for (float x = -1.0f; x <= 1.0f; x += 0.01f)
        CHECK (std::fabs (fold.process (x)) <= 1.0001f);
}

void wavefolderBiasMakesItAsymmetric()
{
    omega::Wavefolder fold;
    fold.setGain (3.0f);
    CHECK (near (fold.process (0.4f), -fold.process (-0.4f), 1.0e-5)); // symmetric without bias
    fold.setBias (0.3f);
    CHECK (std::fabs (fold.process (0.4f) + fold.process (-0.4f)) > 0.05f);
}

// --- Saturation, VCA, smoother ---

void softClipIsLinearThenBounded()
{
    CHECK (omega::softClip (0.5f) == 0.5f);
    CHECK (omega::softClip (-0.7f) == -0.7f);
    CHECK (omega::softClip (0.9f) < 0.9f);
    CHECK (omega::softClip (10.0f) <= 1.0f);
    CHECK (omega::softClip (-10.0f) >= -1.0f);
    CHECK (near (omega::softClip (-0.9f), -omega::softClip (0.9f), 1.0e-6));

    float previous = -2.0f;
    for (float x = -3.0f; x <= 3.0f; x += 0.01f)
    {
        const float y = omega::softClip (x);
        CHECK (y >= previous);
        previous = y;
    }
}

void vcaScalesByControlVoltage()
{
    CHECK (omega::vca (1.0f, 0.0f) == 0.0f);
    CHECK (omega::vca (1.0f, 8.0f) == 1.0f);
    CHECK (near (omega::vca (1.0f, 4.0f), 0.5, 1.0e-6));
    CHECK (omega::vca (1.0f, -3.0f) == 0.0f);
    CHECK (omega::vca (1.0f, 12.0f) == 1.0f);
}

void smootherConvergesToItsTarget()
{
    omega::Smoother s;
    s.prepare (sr, 0.005);
    s.snapTo (0.0f);
    s.setTarget (1.0f);
    float v = 0.0f;
    for (int i = 0; i < (int) (sr * 0.05); ++i)
        v = s.next();
    CHECK (v > 0.999f);
    CHECK (v < 1.0001f);
}

// --- Antiderivative shaper ---

void antiderivativeShaperFollowsItsCurveForSlowSignals()
{
    omega::AntiderivativeShaper<2048> shaper;
    shaper.build ([] (double u) { return std::tanh (2.0 * u); }, 8.0);
    // A slow ramp: each output is the curve's average over a tiny step, so it is the curve itself.
    double worst = 0.0;
    for (int i = 0; i <= 4000; ++i)
    {
        const double u = -3.0 + 6.0 * i / 4000.0;
        const float y = shaper.process ((float) u);
        if (i > 0)
            worst = std::max (worst, std::fabs (y - std::tanh (2.0 * (u - 0.5 * 6.0 / 4000.0))));
    }
    CHECK (worst < 1.0e-3);
}

void antiderivativeShaperReducesAliasing()
{
    // A hard clip of a loud 5 kHz sine at 48 kHz aliases. Measure the energy that is not at a
    // harmonic of 5 kHz: the anti-aliased version must have clearly less of it.
    const auto clip = [] (double u) { return std::clamp (u, -1.0, 1.0); };
    omega::AntiderivativeShaper<4096> shaper;
    shaper.build (clip, 16.0);

    const int n = 4800;
    std::vector<double> plain, smooth;
    for (int i = 0; i < n; ++i)
    {
        const double x = 6.0 * std::sin (2.0 * 3.141592653589793 * 5000.0 * i / 48000.0 + 0.3);
        plain.push_back (clip (x));
        smooth.push_back (shaper.process ((float) x));
    }
    // The clipped sine's harmonics above 24 kHz fold back onto whole kilohertz (5k x odd, mod 48k).
    // Sum the energy on every whole-kilohertz line that is not a true harmonic (a multiple of 5 kHz).
    // Bin width is 10 Hz over 4800 samples, so 1 kHz is bin 100.
    const auto inharmonic = [n] (const std::vector<double>& v)
    {
        double total = 0.0;
        for (int bin = 100; bin < n / 2; bin += 100)
        {
            if (bin % 500 == 0)
                continue;
            double re = 0.0, im = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double a = 2.0 * 3.141592653589793 * bin * i / n;
                re += v[(size_t) i] * std::cos (a);
                im -= v[(size_t) i] * std::sin (a);
            }
            total += re * re + im * im;
        }
        return total;
    };
    CHECK (inharmonic (smooth) < 0.5 * inharmonic (plain));
}

// --- Drift ---

void driftWandersSlowlyWithinItsDepth()
{
    omega::Drift drift;
    drift.prepare (48000.0, 1234u);
    drift.setDepthCents (3.0);
    float lo = 1.0f, hi = -1.0f, biggestStep = 0.0f, previous = drift.next();
    for (int i = 0; i < 48000 * 10; ++i)
    {
        const float x = drift.next();
        lo = std::min (lo, x);
        hi = std::max (hi, x);
        biggestStep = std::max (biggestStep, std::fabs (x - previous));
        previous = x;
    }
    CHECK (hi <= 3.0f / 1200.0f + 1.0e-6f && lo >= -3.0f / 1200.0f - 1.0e-6f);
    CHECK (hi - lo > 1.0f / 1200.0f);      // it does move
    CHECK (biggestStep < 1.0e-6f);         // and never jumps
}

void filterSaturationKeepsAHotResonantFilterBounded()
{
    omega::StateVariableFilter clean, driven;
    for (auto* f : { &clean, &driven })
    {
        f->prepare (48000.0);
        f->setCutoff (800.0);
        f->setResonance (1.0f);
    }
    driven.setSaturation (1.5f);
    float peakClean = 0.0f, peakDriven = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float in = 2.0f * std::sin (2.0f * 3.14159265f * 800.0f * (float) i / 48000.0f);
        peakClean = std::max (peakClean, std::fabs (clean.process (in).low));
        peakDriven = std::max (peakDriven, std::fabs (driven.process (in).low));
    }
    CHECK (std::isfinite (peakDriven));
    CHECK (peakDriven < 0.5f * peakClean); // the resonant peak is tamed
    CHECK (peakDriven > 0.5f);             // but the signal still comes through
}

// --- Ladder filter ---

void ladderFilterRollsOffAtTwentyFourDbPerOctave()
{
    omega::LadderFilter filter;
    filter.prepare (sr);
    filter.setCutoff (1000.0);
    filter.setResonance (0.0f);
    const double passband = gainAt (100.0, [&] (float x) { return filter.process (x * 0.1f) * 10.0f; });
    filter.reset();
    const double octaveUp = gainAt (4000.0, [&] (float x) { return filter.process (x * 0.1f) * 10.0f; });
    CHECK (near (passband, 1.0, 0.1));
    CHECK (toDb (octaveUp / passband) < -36.0); // two octaves above the cutoff: at least ~ -36 dB
}

void ladderFilterResonancePeaksAndSelfOscillates()
{
    omega::LadderFilter plain, resonant;
    plain.prepare (sr);
    resonant.prepare (sr);
    for (auto* f : { &plain, &resonant })
        f->setCutoff (1000.0);
    resonant.setResonance (0.9f);
    const double flat = gainAt (1000.0, [&] (float x) { return plain.process (x * 0.05f) * 20.0f; });
    const double peak = gainAt (1000.0, [&] (float x) { return resonant.process (x * 0.05f) * 20.0f; });
    CHECK (peak > 2.0 * flat);

    // Past the edge it rings by itself from a single impulse, and stays bounded.
    omega::LadderFilter ring;
    ring.prepare (sr);
    ring.setCutoff (1000.0);
    ring.setResonance (1.1f);
    float maxLate = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const float out = ring.process (i == 0 ? 1.0f : 0.0f);
        CHECK (std::isfinite (out));
        if (i > 40000)
            maxLate = std::max (maxLate, std::fabs (out));
    }
    CHECK (maxLate > 0.05f);
    CHECK (maxLate < 4.0f);
}

// Wide open, the filter must fall silent once its input stops: neither stuck at a constant level nor
// ringing above hearing, at any resonance short of self-oscillation.
void ladderFilterFallsSilentAtEveryCutoff()
{
    for (const double rate : { 88200.0, 96000.0, 192000.0 })
        for (const double cutoff : { 1000.0, 8000.0, 16000.0, 20000.0, 26000.0, 32000.0, 80000.0 })
            for (const float resonance : { 0.3f, 0.6f, 0.9f })
            {
                omega::LadderFilter filter;
                filter.prepare (rate);
                filter.setCutoff (cutoff);
                filter.setResonance (resonance);
                const int burst = (int) (0.05 * rate), total = (int) (0.5 * rate);
                float late = 0.0f;
                for (int i = 0; i < total; ++i)
                {
                    const float in = i < burst ? 0.5f * (float) std::sin (6.283185307179586 * 200.0 * i / rate) : 0.0f;
                    const float out = filter.process (in);
                    if (i > total - burst)
                        late = std::max (late, std::fabs (out));
                }
                CHECK (late < 1.0e-3f);
            }
}

// Played as an oscillator, the ringing ladder holds its pitch and level from bass to treble.
void ringingLadderStaysInTune()
{
    for (const float feedback : { 5.0f, 8.0f })
        for (const double hz : { 40.0, 440.0, 5000.0, 12000.0, 19000.0 })
        {
            omega::RingingLadder ladder;
            ladder.prepare (96000.0);
            double first = -1.0, last = 0.0;
            int cycles = -1;
            float previous = 0.0f, loudest = 0.0f;
            for (int i = 0; i < 96000; ++i)
            {
                const float out = ladder.process (i == 0 ? 1.0f : 0.0f, i < 2000 ? 6000.0 : hz, feedback);
                if (i > 48000)
                {
                    loudest = std::max (loudest, std::fabs (out));
                    if (previous < 0.0f && out >= 0.0f)
                    {
                        last = i - out / (out - previous);
                        if (first < 0.0)
                            first = last;
                        ++cycles;
                    }
                }
                previous = out;
            }
            CHECK (near (cycles * 96000.0 / (last - first), hz, 0.006 * hz)); // ten cents
            CHECK (loudest > 0.15f && loudest < 0.4f);
        }
}

void ringingLadderFallsSilentBelowTheEdgeAndStaysBounded()
{
    omega::RingingLadder ladder;
    ladder.prepare (96000.0);
    float late = 0.0f;
    for (int i = 0; i < 96000; ++i)
    {
        const float out = ladder.process (i < 100 ? 1.0f : 0.0f, 200.0, 3.0f);
        if (i > 90000)
            late = std::max (late, std::fabs (out));
    }
    CHECK (late < 1.0e-6f);

    // Pitch thrown about at audio rate with a hard input: loud, never wild.
    omega::WhiteNoise noise;
    bool fine = true;
    for (int i = 0; i < 96000; ++i)
    {
        const float out = ladder.process (10.0f * noise.next(), 5.0 + 60000.0 * std::fabs (noise.next()), 8.0f);
        fine = fine && std::isfinite (out) && std::fabs (out) < 3.0f;
    }
    CHECK (fine);
}

void ladderFilterHighPassRemovesTheBass()
{
    omega::LadderFilter filter;
    filter.prepare (sr);
    filter.setCutoff (2000.0);
    filter.setResonance (0.0f);
    const double low = gainAt (100.0, [&] (float x) { filter.process (x * 0.1f); return filter.highPass() * 10.0f; });
    filter.reset();
    const double high = gainAt (12000.0, [&] (float x) { filter.process (x * 0.1f); return filter.highPass() * 10.0f; });
    CHECK (low < 0.05);
    CHECK (high > 0.5);
}

// The high-pass lets the top through whole, and the low-pass opened past hearing is as loud, at a slow engine rate and a fast one.
void ladderFilterIsTheSameAtEveryRate()
{
    const auto level = [] (double rate, double cutoff, float resonance, double hz, bool highPass)
    {
        omega::LadderFilter filter;
        filter.prepare (rate);
        filter.setCutoff (cutoff);
        filter.setResonance (resonance);
        double sum = 0.0;
        const int n = (int) (rate * 0.2);
        for (int i = 0; i < 2 * n; ++i)
        {
            float out = filter.process (0.1f * (float) std::sin (6.283185307179586 * hz * i / rate));
            if (highPass)
                out = filter.highPass();
            if (i >= n)
                sum += (double) out * out;
        }
        return 10.0 * std::log10 (2.0 * sum / n / 0.01);
    };
    for (const double rate : { 88200.0, 96000.0, 192000.0 })
        for (const double cutoff : { 500.0, 2200.0 })
            CHECK (std::fabs (level (rate, cutoff, 0.2f, 16000.0, true)) < 0.5);
    for (const double cutoff : { 2200.0, 4000.0 })
        CHECK (std::fabs (level (192000.0, cutoff, 0.3f, 10000.0, true) - level (88200.0, cutoff, 0.3f, 10000.0, true)) < 0.6);
    for (const double cutoff : { 5000.0, 60000.0 })
        CHECK (std::fabs (level (192000.0, cutoff, 0.3f, 500.0, false) - level (88200.0, cutoff, 0.3f, 500.0, false)) < 1.3);
}

// Noise is as loud to the ear, and as big, at every rate.
void noiseIsTheSameAtEveryRate()
{
    const auto heard = [] (double rate)
    {
        omega::WhiteNoise noise;
        noise.prepare (rate);
        const double step = 1.0 - std::exp (-6.283185307179586 * 3000.0 / rate);
        double low = 0.0, lower = 0.0, sum = 0.0;
        const int n = (int) (4.0 * rate);
        for (int i = 0; i < n; ++i)
        {
            low += step * ((double) noise.next() - low);
            lower += step * (low - lower);
            sum += lower * lower;
        }
        return 10.0 * std::log10 (sum / n);
    };
    CHECK (std::fabs (heard (88200.0) - heard (96000.0)) < 0.7);
    CHECK (std::fabs (heard (192000.0) - heard (96000.0)) < 0.5);
    CHECK (std::fabs (heard (384000.0) - heard (96000.0)) < 0.5);
}

// --- DC blocker and switch fade ---

void dcBlockerTakesTheOffsetAndLeavesTheBass()
{
    omega::DcBlocker blocker;
    blocker.prepare (sr);
    double sum = 0.0;
    float peak = 0.0f;
    const int total = (int) sr; // a 30 Hz sine sitting at +0.6
    for (int i = 0; i < 2 * total; ++i)
    {
        const float out = blocker.process (0.6f + 0.3f * (float) std::sin (6.283185307179586 * 30.0 * i / sr));
        if (i >= total)
        {
            sum += out;
            peak = std::max (peak, std::fabs (out));
        }
    }
    CHECK (std::fabs (sum / total) < 0.001);
    CHECK (near (peak, 0.3, 0.01));
}

void switchFadeStartsInPlaceThenGlides()
{
    omega::SwitchFade fade;
    fade.prepare (sr, 0.005);
    CHECK (fade.next (true) == 1.0f); // no fade as playback starts
    float previous = 1.0f;
    int samples = 0;
    while (! fade.isOff() && samples < 10000)
    {
        const float v = fade.next (false);
        CHECK (previous - v < 0.01f);
        previous = v;
        ++samples;
    }
    CHECK (near (samples / sr, 0.005, 0.0005));
}

void oscillatorBlendEndsAreTheShapesThemselves()
{
    omega::Oscillator plain, blended;
    for (auto* o : { &plain, &blended })
    {
        o->prepare (sr);
        o->setFrequency (440.0);
    }
    for (int i = 0; i < 1000; ++i)
    {
        const float amount = i < 500 ? 0.0f : 1.0f;
        CHECK (plain.next (i < 500 ? omega::Waveform::saw : omega::Waveform::pulse)
               == blended.nextBlend (omega::Waveform::saw, omega::Waveform::pulse, amount));
    }
}

// --- AD envelope ---

void adEnvelopeAttackThenDecay()
{
    omega::AdEnvelope env;
    env.prepare (sr);
    env.setRounded (false);
    env.setAttackSeconds (0.01);
    env.setDecaySeconds (0.1);
    env.trigger();
    int toPeak = 0;
    float level = 0.0f;
    while (level < 0.999f && toPeak < 48000)
    {
        level = env.next();
        ++toPeak;
    }
    CHECK (near ((double) toPeak / sr, 0.01, 0.002));

    int toTenth = 0;
    while (env.getLevel() > 0.0101f && toTenth < 48000)
    {
        env.next();
        ++toTenth;
    }
    CHECK (near ((double) toTenth / sr, 0.1, 0.01)); // -40 dB in the decay time
}

void adEnvelopeGateHoldsAtThePeak()
{
    omega::AdEnvelope env;
    env.prepare (sr);
    env.setAttackSeconds (0.002);
    env.setDecaySeconds (0.05);
    env.gateOn();
    for (int i = 0; i < 4800; ++i)
        env.next();
    CHECK (near (env.getLevel(), 1.0, 1.0e-4));
    env.gateOff();
    for (int i = 0; i < 4800; ++i)
        env.next();
    CHECK (env.getLevel() < 0.05f);
}

void adEnvelopeCanIgnoreTriggersDuringAttack()
{
    omega::AdEnvelope env;
    env.prepare (sr);
    env.setIgnoreTriggersDuringAttack (true);
    env.setAttackSeconds (0.1);
    env.setDecaySeconds (0.5);
    env.trigger();
    for (int i = 0; i < 2400; ++i)
        env.next();
    const float before = env.getLevel();
    env.trigger(); // mid-attack: must not restart
    env.next();
    CHECK (env.getLevel() > before);
    CHECK (env.isAttacking());
}

void adEnvelopeHeldStaysOpen()
{
    omega::AdEnvelope env;
    env.prepare (sr);
    env.setAttackSeconds (0.001);
    env.setDecaySeconds (0.01);
    env.setHeld (true);
    for (int i = 0; i < 9600; ++i)
        env.next();
    CHECK (env.getLevel() > 0.99f);
    env.setHeld (false);
    for (int i = 0; i < 9600; ++i)
        env.next();
    CHECK (env.getLevel() < 0.01f);
}

// --- Sub divider ---

void subDividerRunsAtAnExactUndertone()
{
    omega::Oscillator master;
    master.prepare (sr);
    master.setFrequency (1200.0);
    omega::SubDivider sub;
    sub.setDivision (3);
    sub.reset();

    // Count the sub saw's upward zero crossings (one per cycle): 1200 Hz / 3 = 400 per second.
    int wraps = 0;
    float previous = 0.0f;
    for (int i = 0; i < 48000; ++i)
    {
        const double before = master.getPhase();
        master.next (omega::Waveform::saw);
        const double inc = 1200.0 / sr;
        const float s = sub.saw (before, inc);
        if (previous < 0.0f && s >= 0.0f)
            ++wraps; // one upward zero crossing per cycle
        previous = s;
        sub.advance (master.getPhase() < before);
    }
    CHECK (wraps >= 399 && wraps <= 401);
}

void subDividerChangesDivisionOnlyAtACycleStart()
{
    omega::SubDivider sub;
    sub.setDivision (2);
    sub.reset();
    sub.setDivision (5);
    CHECK (sub.getDivision() == 2); // not yet
    sub.advance (true);
    sub.advance (true);
    CHECK (sub.getDivision() == 5);
}

void controlMapsAreExponentialAndBipolarIsCentred()
{
    CHECK (near (omega::mapExponential (0.0, 20.0, 20000.0), 20.0, 1.0e-9));
    CHECK (near (omega::mapExponential (1.0, 20.0, 20000.0), 20000.0, 1.0e-6));
    CHECK (near (omega::mapExponential (0.5, 20.0, 20000.0), 632.455, 0.01));
    CHECK (near (omega::bipolar (0.5f), 0.0, 1.0e-6));
    CHECK (omega::offsetDivision (4, 5.0f) == 16);
    CHECK (omega::offsetDivision (4, -5.0f) == 1);
}

void muLawStoresQuietSoundsFinely()
{
    CHECK (omega::mulaw::decode (0xff) == 1.0f && omega::mulaw::decode (0x7f) == -1.0f && omega::mulaw::decode (0) == 0.0f);
    for (int code = 0; code < 256; ++code)
        CHECK (omega::mulaw::decode (omega::mulaw::encode (omega::mulaw::decode ((std::uint8_t) code))) == omega::mulaw::decode ((std::uint8_t) code));
    for (float x = -1.0f; x <= 1.0f; x += 0.00037f) // never further out than half a step: 3 % of the value, or half the smallest step
        CHECK (std::fabs (omega::mulaw::decode (omega::mulaw::encode (x)) - x) <= 0.0325f * std::fabs (x) + 1.3e-4f);
}

// A sine in the memory comes out at the clock's pitch, with the staircase's own images and nothing folded down by the engine.
void steppedSamplePlaysAtItsClock()
{
    std::vector<std::uint8_t> chip (8000);
    for (size_t i = 0; i < chip.size(); ++i)
        chip[i] = omega::mulaw::encode ((float) std::sin (6.283185307179586 * (double) i / 40.0));

    omega::SteppedSample player;
    player.prepare (96000.0);
    const double clock = 23456.0;
    player.start (chip);
    std::vector<float> out;
    while (player.isSounding())
        out.push_back (player.next (clock));
    CHECK (near ((double) out.size() / 96000.0, 8000.0 / clock, 0.001));

    const auto levelAt = [&out] (double hz)
    {
        double re = 0.0, im = 0.0;
        const int n = 30000;
        for (int i = 0; i < n; ++i)
        {
            const double window = 1.0 - std::cos (6.283185307179586 * i / n), angle = 6.283185307179586 * hz * i / 96000.0;
            re += window * out[(size_t) i] * std::cos (angle);
            im += window * out[(size_t) i] * std::sin (angle);
        }
        return toDb (2.0 * std::sqrt (re * re + im * im) / n);
    };
    const double note = clock / 40.0;
    CHECK (near (levelAt (note), 0.0, 0.3));
    CHECK (near (levelAt (clock - note), -33.5, 0.6)); // the staircase's first image: sin(x)/x gives -31.8, the smoothing takes 1.7
    CHECK (levelAt (96000.0 - 4.0 * clock - note) < -58.0); // the fourth image, folded: -44 dB with no smoothing

    // Struck again it starts over, and a tail takes the old value down without a jump.
    omega::CutTail tail;
    tail.prepare (96000.0);
    CHECK (tail.next() == 0.0f);
    tail.cut (0.8f);
    float last = 0.8f;
    for (int i = 0; i < 400; ++i)
    {
        const float now = tail.next();
        CHECK (now <= last && last - now < 0.01f);
        last = now;
    }
    CHECK (last == 0.0f);

    // A loud low note, cut anywhere: shown the note, the tail leaves less of a corner than one that stops dead.
    const auto corner = [] (bool shown)
    {
        double most = 0.0;
        for (int at = 3000; at < 3700; at += 50)
        {
            omega::CutTail t;
            t.prepare (96000.0);
            float now = 0.0f, before = 0.0f;
            for (int i = 0; i < at; ++i)
            {
                before = now;
                now = (float) std::sin (6.283185307 * 150.0 * i / 96000.0);
                if (shown)
                    t.watch (now);
            }
            t.cut (now);
            for (int i = 0; i < 300; ++i)
            {
                const float next = t.next();
                most = std::max (most, (double) std::fabs (next - 2.0f * now + before));
                before = now;
                now = next;
            }
            CHECK (now == 0.0f);
        }
        return most;
    };
    CHECK (corner (true) < 0.4 * corner (false));
}

// A tone made at a lower rate comes out as itself, with nothing of its mirror image above half that rate.
void rateConverterLeavesNoMirrorImage()
{
    constexpr double source = 31250.0, engine = 96000.0;
    const auto levelAt = [] (double tone, double listenedAt)
    {
        omega::RateConverter<2> converter;
        converter.prepare (source, engine);
        double re = 0.0, im = 0.0, weights = 0.0;
        int made = 0;
        constexpr int total = 48000, settle = 1000;
        for (int i = 0; i < settle + total; ++i)
        {
            while (converter.needsInput())
            {
                const float v = (float) std::sin (6.283185307179586 * tone * made++ / source);
                converter.push ({ v, -v });
            }
            const auto out = converter.next();
            if (! near (out[0], -out[1], 1.0e-6))
                return 99.0;
            if (i < settle)
                continue;
            const double window = 0.5 - 0.5 * std::cos (6.283185307179586 * (i - settle) / total), at = 6.283185307179586 * listenedAt * i / engine;
            re += window * out[0] * std::cos (at);
            im += window * out[0] * std::sin (at);
            weights += window;
        }
        return toDb (2.0 * std::sqrt (re * re + im * im) / weights + 1.0e-12);
    };
    for (const double tone : { 100.0, 1000.0, 8000.0 })
    {
        CHECK (near (levelAt (tone, tone), 0.0, 0.1));
        CHECK (levelAt (tone, source - tone) < -70.0);
        CHECK (levelAt (tone, source + tone) < -70.0);
    }
}
} // namespace

// A host may run at a rate too low for a circuit's filter; it must then pass what it can, not blow up.
void circuitFiltersHoldAtLowRates()
{
    for (const double rate : { 1000.0, 8000.0, 16000.0, 44100.0 })
        for (const double hz : { 700.0, 4100.0, 7092.0, 10260.0, 14000.0 })
        {
            omega::circuit::OnePole f;
            f.prepare (rate, hz);
            float most = 0.0f;
            for (int i = 0; i < 2000; ++i)
                most = std::max (most, std::fabs (f.high (i % 2 == 0 ? 1.0f : -1.0f)));
            CHECK (std::isfinite (most) && most <= 2.0f);
        }
}

int main()
{
    circuitFiltersHoldAtLowRates();
    pitchHelpers();
    oscillatorRunsAtItsFrequency();
    oscillatorShapesStayInRange();
    pulseWidthSetsTheDutyCycle();
    phaseModulationShiftsThePhaseButNotThePitch();
    hardSyncRestartsTheCycle();
    whiteNoiseIsZeroMeanBoundedAndRepeatable();
    noiseToneMovesFromDarkToBright();
    envelopeDecaysFortyDecibelsInItsDecayTime();
    envelopeVelocityScalesThePeak();
    envelopeRetriggerNeverJumps();
    aWeakerRetriggerGlidesDown();
    roundedEnvelopesDoNotClick();
    filterLowPassAndHighPassSplitTheSpectrum();
    filterBandPassPeaksAtTheCutoff();
    filterResonancePeaksWithoutThinningTheBass();
    filterStaysStableUnderFastCutoffSweeps();
    wavefolderIsCleanAtUnityGain();
    wavefolderFoldsBackInsteadOfClipping();
    wavefolderBiasMakesItAsymmetric();
    softClipIsLinearThenBounded();
    antiderivativeShaperFollowsItsCurveForSlowSignals();
    antiderivativeShaperReducesAliasing();
    driftWandersSlowlyWithinItsDepth();
    filterSaturationKeepsAHotResonantFilterBounded();
    vcaScalesByControlVoltage();
    smootherConvergesToItsTarget();
    ladderFilterRollsOffAtTwentyFourDbPerOctave();
    ladderFilterResonancePeaksAndSelfOscillates();
    ladderFilterFallsSilentAtEveryCutoff();
    ladderFilterHighPassRemovesTheBass();
    ladderFilterIsTheSameAtEveryRate();
    noiseIsTheSameAtEveryRate();
    ringingLadderStaysInTune();
    ringingLadderFallsSilentBelowTheEdgeAndStaysBounded();
    dcBlockerTakesTheOffsetAndLeavesTheBass();
    switchFadeStartsInPlaceThenGlides();
    oscillatorBlendEndsAreTheShapesThemselves();
    adEnvelopeAttackThenDecay();
    adEnvelopeGateHoldsAtThePeak();
    adEnvelopeCanIgnoreTriggersDuringAttack();
    adEnvelopeHeldStaysOpen();
    subDividerRunsAtAnExactUndertone();
    subDividerChangesDivisionOnlyAtACycleStart();
    controlMapsAreExponentialAndBipolarIsCentred();
    muLawStoresQuietSoundsFinely();
    steppedSamplePlaysAtItsClock();
    rateConverterLeavesNoMirrorImage();

    std::printf (failures == 0 ? "All audio block tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
