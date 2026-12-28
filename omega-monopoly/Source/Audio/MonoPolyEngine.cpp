#include "Audio/MonoPolyEngine.h"

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace omega::monopoly
{
namespace
{
constexpr int controlInterval = 8;
constexpr double middleC = 261.6255653;
constexpr float envReach = 8.0f;    // octaves EG INTENSITY opens or closes the filter at 5
constexpr float bendReach = 1.0f, bendFilterReach = 4.0f, wheelReach = 1.0f, wheelFilterReach = 3.0f; // octaves, the wheels' knobs at 10
constexpr float crossReach = 3.0f, freqModReach = 4.0f; // octaves
constexpr float narrowest = 0.03f;  // of the cycle, a pulse's high part at 10
constexpr float lowRange = 0.316f;  // OUTPUT's LOW: 10 dB down
constexpr float detuneOctaves = 50.0f / 1200.0f;
constexpr float detuneOf[numVcos] = { 1.0f, -1.0f, 0.45f, -0.45f };

float clamp01 (float v) noexcept { return std::clamp (v, 0.0f, 1.0f); }
float audioTaper (float v) noexcept { return v * v; }
float voltsOf (int note) noexcept { return (float) (note - 60) / 12.0f; }
constexpr float socketZero = 2.0f; // 0 V in a socket is two octaves under middle C
} // namespace

PatchBay MonoPolyEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "cvOut", "CV OUT", K::cv }, { "trigOut", "TRIG OUT", K::gate }, { "output", "OUTPUT", K::audio } },
                     { { "cvIn", "CV IN", K::cv }, { "trigIn", "TRIG IN", K::gate }, { "vco", "VCO", K::cv }, { "vcf", "VCF", K::cv }, { "arpeggio", "ARPEGGIO", K::clock } });
}

MonoPolyEngine::MonoPolyEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < settings.choices.size(); ++i)
        settings.choices[i] = choiceSpecs[i].initially;
}

void MonoPolyEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    noise.prepare (sampleRate);
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    for (size_t v = 0; v < vcos.size(); ++v)
    {
        vcos[v].prepare (sampleRate);
        drifts[v].prepare (sampleRate, 0x31c7u + 0x1357u * (std::uint32_t) v);
        drifts[v].setDepthCents (2.5);
        for (auto& s : shapes[v])
            s.prepare (sampleRate);
        pwms[v].prepare (sampleRate);
        sounding[v].prepare (sampleRate, 0.003);
    }
    for (auto& s : mg1Shapes)
        s.prepare (sampleRate);
    for (auto& s : pwmSources)
        s.prepare (sampleRate);
    for (auto& w : wheelPlaces)
        for (auto& s : w)
            s.prepare (sampleRate);
    for (auto* s : { &effectsOn, &freqModFromEnv, &crossOn, &singlePair })
        s->prepare (sampleRate);
    filter.prepare (sampleRate);
    beforeAmp.prepare (sampleRate);
    filterEnv.prepare (sampleRate);
    ampEnv.prepare (sampleRate);
    clock.prepare (sampleRate);
    clockEdge.reset();
    outsideEdge.reset();
    outsideOn = false;
    trigGap = 0;
    bay.clear();
    mgShare = (float) (1.0 - std::exp (-1.0 / (0.0004 * sampleRate)));
    slowShare = (float) (1.0 - std::exp (-1.0 / (0.005 * sampleRate)));
    mg1Phase = mg2Phase = 0.0;
    mg1Smoothed = trackedPitch = trackedTarget = 0.0f;
    pitch = {};
    controlCounter = 0;
    allNotesOff();
    assigner.reset();
    setUpAssigner();
}

void MonoPolyEngine::setUpAssigner() noexcept
{
    const int groups = choice (effects) == 0 ? numVcos : choice (modPairs) == 0 ? 2 : 1;
    assigner.setUp ((KeyAssign) choice (keyAssign), groups, choice (autoDamp) == 1);
}

void MonoPolyEngine::setSettings (const Settings& s)
{
    const auto was = settings;
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    if (std::exchange (firstSettings, false))
    {
        setUpAssigner();
        return;
    }
    // CHORD MEMORY pressed with keys down: they are the chord.
    if (choice (keyAssign) == assignChord && was.choices[keyAssign] != assignChord)
        assigner.remember();
    setUpAssigner();

    if (was.choices[hold] == 1 && choice (hold) == 0)
        dropLetGo();
    if (const int before = was.choices[arpMode], now = choice (arpMode); before != now)
    {
        if (before == arpOff) // it takes over the keys that are down
        {
            arpKeys = assigner.held();
            assigner.releaseAll();
            arpAt = -1;
        }
        else if (now == arpOff)
        {
            assigner.releaseAll();
            arpKeys.clear();
            for (int i = 0; i < fingers.size(); ++i)
                startNote (fingers.at (i));
        }
        else if (now == arpOn)
            dropLetGo();
    }
}

// HOLD or LATCH let go: only the keys under fingers stay.
void MonoPolyEngine::dropLetGo() noexcept
{
    if (choice (hold) == 1)
        return;
    for (int note = 0; note < 128; ++note)
        if (! fingers.has (note))
        {
            if (choice (arpMode) != arpLatch)
                arpKeys.release (note);
            if (! arpeggiates())
                assigner.release (note);
        }
}

void MonoPolyEngine::startNote (int note) noexcept
{
    if (! assigner.anyHeld() || choice (trigger) == 0)
        triggerNow = true;
    assigner.press (note);
    outsideOn = false;
    trackedTarget = voltsOf (note);
}

void MonoPolyEngine::noteOn (int midiNote, int) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    const bool first = fingers.size() == 0;
    fingers.press (midiNote);
    if (! arpeggiates())
        return startNote (midiNote);

    if (first && choice (arpMode) == arpLatch && choice (hold) == 0)
        arpKeys.clear(); // a new chord takes the latched one's place
    if (arpKeys.size() == 0)
    {
        arpAt = -1;
        if (! (settings.hostSync && songPlays) && ! clock.isMidiClockActive()) // the first key starts MG 2 over, so its note comes at once
        {
            mg2Phase = 0.0;
            clockEdge.reset();
        }
    }
    arpKeys.press (midiNote);
}

void MonoPolyEngine::noteOff (int midiNote) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    fingers.release (midiNote);
    if (choice (hold) == 1)
        return;
    if (arpeggiates())
    {
        if (choice (arpMode) != arpLatch)
            arpKeys.release (midiNote);
        return;
    }
    assigner.release (midiNote);
    if (choice (keyAssign) == assignUnison && assigner.anyHeld())
        trackedTarget = voltsOf (assigner.noteOf (0));
}

void MonoPolyEngine::allNotesOff() noexcept
{
    fingers.clear();
    arpKeys.clear();
    assigner.releaseAll();
    arpAt = -1;
    stepGate = false;
}

void MonoPolyEngine::stepArpeggio() noexcept
{
    stepGate = false;
    const int keyCount = arpKeys.size(), length = keyCount * (choice (arpRange) + 1);
    if (length == 0)
        return;
    const int order = choice (arpOrder);
    if (arpAt < 0 || arpAt >= length)
    {
        arpUpwards = order != orderDown;
        arpAt = arpUpwards ? 0 : length - 1;
    }
    else if (order == orderUpDown)
    {
        if (length == 1)
            arpAt = 0;
        else
        {
            if (arpUpwards ? arpAt == length - 1 : arpAt == 0)
                arpUpwards = ! arpUpwards;
            arpAt += arpUpwards ? 1 : -1;
        }
    }
    else
    {
        arpUpwards = order == orderUp;
        arpAt = (arpAt + (arpUpwards ? 1 : length - 1)) % length;
    }
    int note = arpKeys.lowest();
    for (int i = arpAt % keyCount; i > 0; --i)
        note = arpKeys.above (note);
    note = std::min (127, note + 12 * (arpAt / keyCount));
    assigner.releaseAll();
    startNote (note);
    triggerNow = true;
    stepGate = true;
}

float MonoPolyEngine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();

    // ---- The two modulation generators
    mg1Phase += (double) k[mg1Rate] / sampleRate;
    mg1Phase -= std::floor (mg1Phase);
    const float triangle1 = (float) (1.0 - 4.0 * std::fabs (mg1Phase - 0.5)), saw1 = (float) (2.0 * mg1Phase - 1.0);
    const float mg1Forms[] = { triangle1, -saw1, saw1, mg1Phase < 0.5 ? 1.0f : -1.0f };
    float mg1Now = 0.0f;
    for (int i = 0; i < 4; ++i)
        mg1Now += mg1Shapes[(size_t) i].next (choice (mg1Wave) == i) * mg1Forms[i];
    mg1Smoothed += mgShare * (mg1Now - mg1Smoothed);
    mg2Phase += (double) k[mg2Rate] / sampleRate;
    mg2Phase -= std::floor (mg2Phase);
    const float mg2 = (float) (1.0 - 4.0 * std::fabs (mg2Phase - 0.5));

    // ---- The arpeggiator, stepped by MG 2 or by the song
    const float songClock = clock.next();
    const bool withSong = clock.isMidiClockActive() || (settings.hostSync && songPlays);
    const float clockNow = bay.isCabled (inArpeggio) ? bay.read (inArpeggio) : withSong ? songClock : mg2Phase < 0.5 ? 5.0f : 0.0f;
    if (clockEdge.process (clockNow) && arpeggiates())
        stepArpeggio();
    if (clockNow <= 2.5f || arpKeys.size() == 0)
        stepGate = false;

    // ---- The envelopes
    gateNow = arpeggiates() ? stepGate : assigner.anyHeld();
    if (outsideEdge.process (bay.read (inTrig)))
        outsideOn = triggerNow = true;
    gateNow = gateNow || (outsideOn && outsideEdge.isHigh());
    const bool cabledPitch = bay.isCabled (inCv);
    const float cablePitch = bay.read (inCv) - socketZero;
    if (cabledPitch)
        trackedTarget = cablePitch;
    if (controlCounter-- <= 0)
    {
        controlCounter = controlInterval - 1;
        filterEnv.setTimes (k[filterAttack], k[filterDecay], k[filterRelease]);
        ampEnv.setTimes (k[ampAttack], k[ampDecay], k[ampRelease]);
        filterEnv.setSustain (k[filterSustain]);
        ampEnv.setSustain (k[ampSustain]);
        const double seconds = k[portamento] < 0.005f ? 0.0 : 0.004 * std::pow (600.0, (double) k[portamento]); // to 2.4 s
        glideShare = seconds <= 0.0 ? 1.0f : (float) (1.0 - std::exp (-1.0 / (0.3 * seconds * sampleRate)));
    }
    filterEnv.setGate (gateNow);
    ampEnv.setGate (gateNow);
    if (std::exchange (triggerNow, false) && gateNow)
    {
        filterEnv.trigger();
        ampEnv.trigger();
        trigGap = trigWasHigh ? (int) (0.001 * sampleRate) : 0;
    }
    trigWasHigh = gateNow;
    trigGap = std::max (0, trigGap - 1);
    bay.write (outTrig, gateNow && trigGap == 0 ? PatchBay::fiveVolts : 0.0f);
    const float envF = filterEnv.next(), envA = ampEnv.next();

    // ---- The wheels, each to one of three places
    bend += slowShare * (bendTarget - bend);
    wheel += slowShare * (midiWheel - wheel);
    const float bent = bend * k[bendAmount], waved = mg1Smoothed * clamp01 (k[modWheel] + wheel) * audioTaper (k[mg1Amount]);
    std::array<float, numWheelPlaces> bendAt, waveAt;
    for (size_t i = 0; i < bendAt.size(); ++i)
    {
        bendAt[i] = bent * wheelPlaces[0][i].next (choice (bendTo) == (int) i);
        waveAt[i] = waved * wheelPlaces[1][i].next (choice (mg1To) == (int) i);
    }
    const float toOne = bendReach * bendAt[toVco] + wheelReach * waveAt[toVco]; // VCO 1's, or with the effects on its slaves'
    const float toAll = bendReach * bendAt[toPitch] + wheelReach * waveAt[toPitch];

    // ---- The oscillators, a master always before its slaves
    const float fx = effectsOn.next (choice (effects) == 1), fromEnv = freqModFromEnv.next (choice (freqModSource) == 1);
    const float crossed = fx * crossOn.next (choice (modMode) != modeSync), single = singlePair.next (choice (modPairs) == 1);
    const bool synced = choice (effects) == 1 && choice (modMode) != modeXMod;
    const float slaveBend = fx * (freqModReach * audioTaper (k[freqMod]) * (fromEnv * envF + (1.0f - fromEnv) * 0.5f * mg1Smoothed) + toOne);
    const float crossDepth = crossed * crossReach * audioTaper (k[crossMod]);

    const float sweep[] = { 0.5f * (mg2 + 1.0f), 0.5f * (mg1Smoothed + 1.0f), envF };
    float modulation = 0.0f;
    for (int i = 0; i < 3; ++i)
        modulation += pwmSources[(size_t) i].next (choice (pwmSource) == i) * sweep[i];
    const float half = 0.5f - narrowest;
    const float widthPwm = 0.5f - half * clamp01 (k[pwmAmount] * modulation), widthPw = 0.5f - half * clamp01 (k[pulseWidth]);

    octaveShift += slowShare * ((float) (choice (transpose) - 1) - octaveShift);
    trackedPitch += glideShare * (trackedTarget - trackedPitch);
    bay.write (outCv, trackedPitch + octaveShift + socketZero);
    const float common = k[masterTune] / 12.0f + toAll + octaveShift + bay.read (inVco);
    const float tunes[] = { 0.0f, k[tune2], k[tune3], k[tune4] };
    std::array<float, numVcos> waves {};
    float mix = 0.0f;
    for (size_t v = 0; v < vcos.size(); ++v)
    {
        const bool secondPair = v == 3; // VCO 4 follows 3 in DOUBLE; VCO 3 follows 1 only in SINGLE
        const float slave = v == 0 ? 0.0f : v == 2 ? single : 1.0f;
        const float master = secondPair ? single * waves[0] + (1.0f - single) * waves[2] : waves[0];
        pitch[v] += glideShare * ((cabledPitch ? cablePitch : voltsOf (assigner.noteOf ((int) v))) - pitch[v]);
        const float octaves = pitch[v] + (float) (choice ((Choice) (octave1 + (int) v)) - 1) + tunes[v] / 12.0f + common + detuneOf[v] * detuneOctaves * k[detune]
                            + drifts[v].next() + slave * (slaveBend + crossDepth * master) + (v == 0 ? (1.0f - fx) * toOne : 0.0f);
        hertz[v] = std::min (middleC * std::exp2 ((double) octaves), 0.45 * sampleRate);

        const int wave = choice ((Choice) (wave1 + (int) v));
        const float asPwm = pwms[v].next (wave != wavePw);
        double restart = -1.0;
        if (synced && v > 0)
        {
            const bool toFirst = choice (modPairs) == 1 || v == 1;
            restart = toFirst ? vcos[0].getWrap() : secondPair ? vcos[2].getWrap() : -1.0;
        }
        vcos[v].next (hertz[v], (double) (asPwm * widthPwm + (1.0f - asPwm) * widthPw), restart);
        waves[v] = shapes[v][0].next (wave == waveTriangle) * vcos[v].getTriangle() - shapes[v][1].next (wave == waveSaw) * vcos[v].getSaw()
                 + shapes[v][2].next (wave >= wavePwm) * vcos[v].getPulse();
        mix += sounding[v].next (outsideOn || assigner.isOn ((int) v)) * audioTaper (k[(size_t) (level1 + (int) v)]) * waves[v];
    }
    mix = 0.4f * (mix + audioTaper (k[noiseLevel]) * noise.next());

    // ---- The filter
    const double open = (double) (envReach * k[envAmount] * envF + k[keyTrack] * (trackedPitch + octaveShift)
                                  + bendFilterReach * bendAt[toFilter] + wheelFilterReach * waveAt[toFilter] + bay.read (inVcf));
    const double cutoffHz = std::clamp ((double) k[cutoff] * std::exp2 (open), 8.0, 0.42 * sampleRate);
    const float filtered = filter.process (mix, cutoffHz, 1.12f * RingingLadder::edge * clamp01 (k[resonance]));

    // ---- The amplifier
    const float range = choice (outputRange) == 2 ? 1.0f : choice (outputRange) == 1 ? lowRange : 0.0f;
    outputGain += slowShare * (range - outputGain);
    const float out = softClip (4.5f * beforeAmp.process (filtered) * envA * audioTaper (k[volume])) * outputGain;
    bay.write (outAudio, PatchBay::fiveVolts * out);
    return out;
}
} // namespace omega::monopoly
