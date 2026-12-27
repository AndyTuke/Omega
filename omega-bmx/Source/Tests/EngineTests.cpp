// Unit tests for the BMX's circuit, voices and patterns. Plain executable, run by CTest.
// With a folder as argument it also writes each pad and a few beats there as raw 32-bit float samples, to look at or hear.

#include "Audio/BmxCircuit.h"
#include "Audio/BmxEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::atomic<int> failures { 0 }; // the tests run side by side

using namespace omega::bmx;
using omega::Loudness;
constexpr double rate = 96000.0;

// The sequencer stopped, and every pan in the middle, so that one side shows everything.
Settings still()
{
    Settings s;
    for (int i = 0; i < numKnobs; ++i)
        s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
    for (int c = 0; c < numCards; ++c)
        s.knobs[(size_t) (firstPan + c)] = 0.0f;
    s.run = false;
    s.hostSync = false;
    return s;
}

std::unique_ptr<BmxEngine> make (const Settings& s, double sampleRate = rate)
{
    auto e = std::make_unique<BmxEngine>();
    e->setSettings (s);
    e->prepare (sampleRate);
    e->setSettings (s);
    return e;
}

std::vector<float> render (BmxEngine& e, int samples)
{
    std::vector<float> out ((size_t) samples);
    for (auto& v : out)
        v = e.tick().left;
    return out;
}

std::vector<float> renderHit (int voice, const Settings& s, double seconds, float velocity = 1.0f, double sampleRate = rate)
{
    auto e = make (s, sampleRate);
    e->hit (voice, velocity);
    return render (*e, (int) (seconds * sampleRate));
}

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float v : s)
        m = std::max (m, std::fabs (v));
    return m;
}

double energy (const std::vector<float>& s, double from = 0.0, double to = 100.0) // seconds
{
    double sum = 0.0;
    for (size_t i = (size_t) (from * rate); i < std::min (s.size(), (size_t) (to * rate)); ++i)
        sum += (double) s[i] * s[i];
    return sum;
}

double decibels (double ratio) { return 20.0 * std::log10 (std::max (ratio, 1.0e-9)); }
bool close (double a, double b, double share) { return std::fabs (a / b - 1.0) <= share; }
bool within (double a, double b, double distance) { return std::fabs (a - b) <= distance; }

double lengthOf (const std::vector<float>& s, float share) // seconds until it has fallen below a share of its peak for good
{
    const float limit = share * peak (s);
    size_t last = 0;
    for (size_t i = 0; i < s.size(); ++i)
        if (std::fabs (s[i]) > limit)
            last = i;
    return (double) last / rate;
}

double strongest (const std::vector<float>& s, double low, double high)
{
    double best = 0.0, at = 0.0;
    for (double hz = low; hz < high; hz *= 1.004)
    {
        const double c = 2.0 * std::cos (6.283185307179586 * hz / rate);
        double a = 0.0, b = 0.0;
        for (const float x : s)
        {
            const double n = x + c * a - b;
            b = a;
            a = n;
        }
        if (const double p = a * a + b * b - c * a * b; p > best)
        {
            best = p;
            at = hz;
        }
    }
    return at;
}

// ---- The circuit, against figures worked out separately from the diagrams (docs/bmx/design.md)

void circuitGivesTheDiagramsFigures()
{
    const auto level = [] (int voice) { return decibels (circuit::dividerFor (voice).at (circuit::fullVolts) / circuit::loudestVolts); };
    CHECK (within (level (bass1), -9.9, 0.3) && within (level (bass2), -5.9, 0.3) && within (level (bass3), 0.0, 0.01));
    CHECK (within (level (snare1), -9.7, 0.3) && within (level (snare2), -4.3, 0.3) && within (level (snare3), 0.0, 0.01));
    CHECK (within (level (ride1), -9.7, 0.3) && within (level (ride2), -6.1, 0.3) && within (level (crash), 0.0, 0.01));
    CHECK (within (level (closedHat), level (accentHat), 0.01) && within (level (openHat) - level (closedHat), 1.7, 0.2));
    CHECK (within (level (tom1), 0.0, 0.01) && within (level (tom6), 0.0, 0.01));

    CHECK (close (circuit::pitchRatio (tom1), 1.356, 0.01) && close (circuit::pitchRatio (tom2), 1.153, 0.01) && circuit::pitchRatio (tom3) == 1.0);
    CHECK (close (circuit::timerHz (10.0 / 3.0), 25700.0, 0.01));

    // The whole filter: level to its corner, then very steep.
    const auto gain = [] (bool bright, double hz)
    {
        double g = 1.0;
        for (int i = 0; i < circuit::filterStages; ++i)
        {
            const auto s = circuit::filterStage (bright, i);
            const double x = hz / s.hz;
            g /= std::hypot (1.0 - x * x, x / s.q);
        }
        return decibels (g);
    };
    for (const double hz : { 100.0, 1000.0, 4000.0, 8000.0, 9800.0 })
        CHECK (within (gain (false, hz), 0.0, 1.5));
    CHECK (within (gain (false, 12000.0), -18.6, 1.0) && gain (true, 15500.0) > -4.0 && gain (true, 20000.0) < -25.0);

    // The decays of real cards sit where the knobs start.
    CHECK (close (circuit::decayMicrofarads (knobSpecs[firstDecay + bassCard].defaultValue), 3.3, 0.01));
    CHECK (close (circuit::decayMicrofarads (knobSpecs[firstDecay + hatCard].defaultValue), 2.2, 0.01));
    CHECK (close (circuit::decayMicrofarads (knobSpecs[firstDecay + toms1Card].defaultValue), 6.8, 0.01));

    const auto middle = circuit::mixerGains (1.0, 0.0), left = circuit::mixerGains (1.0, -1.0);
    CHECK (close (middle.left, middle.right, 1.0e-9) && close (left.left, 1.0, 1.0e-9) && left.right < 1.0e-9 && circuit::mixerGains (0.0, 0.0).left == 0.0);
}

// ---- The voices

void everyPadSoundsAndStops()
{
    for (int v = 0; v < numVoices; ++v)
    {
        auto e = make (still());
        CHECK (peak (render (*e, 4800)) == 0.0f); // silent until struck
        e->hit (v, 1.0f);
        const auto s = render (*e, (int) (1.2 * rate));
        std::printf ("  %-13s peak %.3f, energy %6.1f, to -40 dB %.0f ms\n", voiceNames[v], (double) peak (s), energy (s), 1000.0 * lengthOf (s, 0.01f));
        CHECK (peak (s) > 0.03f && peak (s) < 0.8f);
        CHECK (peak ({ s.end() - 4800, s.end() }) < 1.0e-4f);
        CHECK (close (peak (renderHit (v, still(), 0.8, 0.5f)), 0.25 * peak (s), 0.1));
        CHECK (peak (renderHit (v, still(), 0.2, 0.0f)) == 0.0f);
    }
}

void doesNotDependOnTheRate()
{
    for (const int v : { (int) bass3, (int) snare3, (int) tom6, (int) crash, (int) tambourine2 })
    {
        const double at96 = energy (renderHit (v, still(), 1.0)) / 96000.0;
        for (const double sampleRate : { 88200.0, 192000.0 })
        {
            const auto s = renderHit (v, still(), 1.0, 1.0f, sampleRate);
            const double db = 10.0 * std::log10 (energy (s) / sampleRate / at96);
            if (std::fabs (db) > 0.7)
                std::printf ("  voice %d at %.0f Hz: %.2f dB\n", v, sampleRate, db);
            CHECK (std::fabs (db) < 0.7); // the tambourine is all top, where hiding the engine's own steps costs a little
        }
    }
}

// The six toms go down in pitch, three from each recording; TUNE moves pitch and length together.
void pitches()
{
    double last = 1.0e9;
    for (int v = tom1; v <= tom6; ++v)
    {
        const double hz = strongest (renderHit (v, still(), 0.4), 45.0, 400.0);
        std::printf ("  %s %.0f Hz\n", voiceNames[v], hz);
        CHECK (hz < 0.97 * last);
        last = hz;
    }
    auto low = still(), high = still();
    low.knobs[firstTune + toms1Card] = -7.0f;
    high.knobs[firstTune + toms1Card] = 5.0f;
    CHECK (close (strongest (renderHit (tom3, high, 0.6), 60.0, 500.0) / strongest (renderHit (tom3, low, 0.6), 40.0, 250.0), 2.0, 0.06));
    low.knobs[firstDecay + toms1Card] = high.knobs[firstDecay + toms1Card] = 1.0f;
    CHECK (close (lengthOf (renderHit (tom3, low, 1.0), 0.05f) / lengthOf (renderHit (tom3, high, 1.0), 0.05f), 2.0, 0.15));
}

// One recording, cut soon, later or not at all; DECAY moves the first two and leaves the open one.
void hats()
{
    const auto s = still();
    const double closed = lengthOf (renderHit (closedHat, s, 0.5), 0.05f), accent = lengthOf (renderHit (accentHat, s, 0.5), 0.05f),
                 open = lengthOf (renderHit (openHat, s, 0.5), 0.05f);
    std::printf ("  hats: %.0f ms closed, %.0f accent, %.0f open\n", 1000.0 * closed, 1000.0 * accent, 1000.0 * open);
    CHECK (closed < 0.14 && accent > closed + 0.025 && open > accent + 0.03);
    auto longer = s;
    longer.knobs[firstDecay + hatCard] = 0.7f;
    CHECK (lengthOf (renderHit (closedHat, longer, 0.5), 0.05f) > 1.4 * closed);
    CHECK (close (lengthOf (renderHit (openHat, longer, 0.5), 0.05f), open, 0.01));

    // A card with no capacitor of its own fades too once DECAY is turned down.
    auto tight = s;
    tight.knobs[firstDecay + snareCard] = 0.15f;
    CHECK (lengthOf (renderHit (snare3, tight, 0.5), 0.05f) < 0.5 * lengthOf (renderHit (snare3, s, 0.5), 0.05f));
}

void cardsPlayOneSoundAtATime()
{
    for (int card = 0; card < numCards; ++card)
    {
        const int first = card * padsPerCard + 2, second = card * padsPerCard;
        auto e = make (still()), alone = make (still());
        e->hit (first, 1.0f);
        render (*e, 2000);
        e->hit (second, 1.0f);
        alone->hit (second, 1.0f);
        render (*e, 1800); // the cut one is let down in 3 ms, and the filter has rung out
        render (*alone, 1800);
        double apart = 0.0;
        for (int i = 0; i < 3000; ++i)
        {
            e->tick();
            alone->tick();
            apart = std::max (apart, (double) std::fabs (e->cardValue (card) - alone->cardValue (card)));
        }
        CHECK (apart < 1.0e-4);
    }
    auto e = make (still()); // the eight cards sound together
    for (int card = 0; card < numCards; ++card)
        e->hit (card * padsPerCard + 2, 1.0f);
    std::array<float, numCards> loudest {};
    for (int i = 0; i < 4000; ++i)
    {
        e->tick();
        for (int c = 0; c < numCards; ++c)
            loudest[(size_t) c] = std::max (loudest[(size_t) c], std::fabs (e->cardValue (c)));
    }
    for (const float l : loudest)
        CHECK (l > 0.1f);
}

void bitsAndDrive()
{
    auto s = still();
    const auto plain = renderHit (bass3, s, 0.3);
    s.knobs[firstBits + bassCard] = 3.0f;
    const auto coarse = renderHit (bass3, s, 0.3);
    double difference = 0.0;
    for (size_t i = 0; i < plain.size(); ++i)
        difference += (double) (plain[i] - coarse[i]) * (plain[i] - coarse[i]);
    CHECK (difference > 0.003 * energy (plain) && energy (coarse) > 0.5 * energy (plain) && energy (coarse) < 2.0 * energy (plain));

    s = still();
    s.knobs[firstDrive + bassCard] = 0.8f;
    const auto driven = renderHit (bass3, s, 0.3);
    const double plainThick = energy (plain) / (peak (plain) * peak (plain)), drivenThick = energy (driven) / (peak (driven) * peak (driven));
    CHECK (drivenThick > 1.4 * plainThick && peak (driven) < 1.3f * peak (plain));
}

// ---- Clicks and safety

// A tom struck again while it sounds, softly, so that what is heard is the cut and not the new blow.
void cuttingASoundOffDoesNotClick()
{
    for (const int v : { (int) tom3, (int) tom6 })
    {
        auto s = still();
        s.knobs[firstDecay + cardOf (v)] = 1.0f;
        // Against the drum left alone: its own 8-bit steps are as loud as this while it is.
        double heard[2] {};
        for (const bool cutting : { false, true })
        {
            auto e = make (s);
            double click = 0.0, loud = 1.0e-9;
            for (int go = 0; go < 16; ++go)
            {
                omega::tests::ClickFilter filter (rate);
                const int cut = 6000 + 137 * go;
                e->hit (v, 1.0f);
                for (int i = 0; i < 12000; ++i)
                {
                    if (cutting && i == cut)
                        e->hit (v, 0.03f);
                    const double x = e->tick().left, high = filter.process (x);
                    loud = std::max (loud, std::fabs (x));
                    if (i >= cut)
                        click = std::max (click, std::fabs (high));
                }
            }
            heard[cutting ? 1 : 0] = decibels (click / loud);
        }
        std::printf ("  %s cut off: %.1f dB, left alone %.1f\n", voiceNames[v], heard[1], heard[0]);
        CHECK (heard[1] < std::max (-40.0, heard[0] + 1.0));
    }
}

// Every knob thrown from end to end while the low tom rings.
void nothingClicksWhenMoved()
{
    std::vector<std::thread> workers;
    for (int worker = 0; worker < 4; ++worker)
        workers.emplace_back ([worker]
        {
            for (int k = worker; k < numKnobs; k += 4)
            {
                auto s = still();
                s.knobs[firstDecay + toms2Card] = 1.0f;
                auto e = make (s);
                omega::tests::ClickFilter filter (rate);
                double click = 0.0, rest = 0.0, loud = 1.0e-9; // rest: the drum's own top, in the moment before the knob moves
                for (int go = 0; go < 6; ++go)
                {
                    e->hit (tom6, 1.0f);
                    for (int i = 0; i < 14000; ++i)
                    {
                        const int moved = 6500 + 131 * go;
                        if (i == moved)
                        {
                            s.knobs[(size_t) k] = go % 2 == 0 ? knobSpecs[k].max : knobSpecs[k].min;
                            e->setSettings (s);
                        }
                        const double x = e->tick().right, high = filter.process (x);
                        loud = std::max (loud, std::fabs (x));
                        if (i >= moved - 500)
                            (i < moved ? rest : click) = std::max (i < moved ? rest : click, std::fabs (high));
                    }
                }
                // Four octaves of tuning, one bit in place of twelve, and 26 dB of drive bring a top of their own.
                const bool rougher = k == firstTune + toms2Card || k == firstBits + toms2Card || k == firstDrive + toms2Card;
                const double db = decibels (click / loud);
                if (db > (rougher ? -8.0 : -36.0))
                    std::printf ("  knob %s: %.1f dB\n", knobSpecs[k].id, db);
                CHECK (db < (rougher ? -8.0 : -36.0) || click < 1.4 * rest);
            }
        });
    for (auto& w : workers)
        w.join();
}

void safeAtEverySetting()
{
    for (int corner = 0; corner < 24; ++corner)
    {
        auto s = still();
        for (int k = 0; k < numKnobs; ++k)
            s.knobs[(size_t) k] = (((unsigned) (corner * 64 + k) * 2654435761u) >> 16) & 1u ? knobSpecs[k].max : knobSpecs[k].min;
        s.filterOn = corner % 2 != 0;
        s.highPass = corner % 4 == 3;
        s.sent = corner % 3 != 0 ? 0xffu : 0x0fu;
        auto e = make (s);
        bool good = true;
        for (int i = 0; i < 24000; ++i)
        {
            if (i % 1500 == 0)
                for (int v = 0; v < numVoices; ++v)
                    e->hit ((v + i / 1500) % numVoices, 1.0f);
            const auto x = e->tick();
            good = good && std::isfinite (x.left) && std::isfinite (x.right) && std::max (std::fabs (x.left), std::fabs (x.right)) <= 1.0f;
        }
        CHECK (good);
    }
}

// ---- MIDI, the mixer and the sequencer

void notesPlayTheirPads()
{
    std::vector<int> found ((size_t) numVoices, 0);
    for (int n = 0; n < 128; ++n)
        if (const int v = BmxEngine::voiceOfNote (n); v >= 0)
            ++found[(size_t) v];
    for (const int f : found)
        CHECK (f >= 1);
    CHECK (BmxEngine::voiceOfNote (36) == bass3 && BmxEngine::voiceOfNote (38) == snare3 && BmxEngine::voiceOfNote (42) == closedHat);
    auto e = make (still());
    e->noteOn (60, 1.0f);
    CHECK (peak (render (*e, 4800)) == 0.0f);
    e->noteOn (36, 1.0f);
    CHECK (peak (render (*e, 4800)) > 0.1f);
}

void mixer()
{
    auto s = still();
    s.muted = 1u << snareCard;
    CHECK (peak (renderHit (snare3, s, 0.2)) == 0.0f && peak (renderHit (bass3, s, 0.2)) > 0.1f);
    s.muted = 0;
    s.soloed = 1u << bassCard;
    CHECK (peak (renderHit (snare3, s, 0.2)) == 0.0f && peak (renderHit (bass3, s, 0.2)) > 0.1f);

    // New, the original's places: the bass in the middle, toms 1 to 3 left and 4 to 6 right.
    Settings fresh = still();
    for (int c = 0; c < numCards; ++c)
        fresh.knobs[(size_t) (firstPan + c)] = knobSpecs[firstPan + c].defaultValue;
    const auto side = [&] (int voice)
    {
        auto e = make (fresh);
        e->hit (voice, 1.0f);
        double left = 0.0, right = 0.0;
        for (int i = 0; i < 9600; ++i)
        {
            const auto v = e->tick();
            left += v.left * v.left;
            right += v.right * v.right;
        }
        return 0.5 * decibels (right / left);
    };
    CHECK (within (side (bass3), 0.0, 0.1) && side (tom1) < -15.0 && side (tom4) > 15.0 && side (snare3) < -5.0 && side (openHat) > 5.0);

    // Sent through the wave designer and the filter with both at rest, a sound is the same; shortened, its tail goes.
    s = still();
    const auto plain = renderHit (snare3, s, 0.3);
    s.sent = 1u << snareCard;
    const auto through = renderHit (snare3, s, 0.3);
    for (size_t i = 0; i < plain.size(); ++i)
        CHECK (std::fabs (plain[i] - through[i]) < 1.0e-5f);
    s.knobs[sustain] = -1.0f;
    CHECK (energy (renderHit (snare3, s, 0.3), 0.06) < 0.5 * energy (plain, 0.06));
}

Settings running()
{
    auto s = still();
    s.run = true;
    s.knobs[tempo] = 120.0f; // a step is 12000 samples
    return s;
}

struct Heard { int sample; float loudest; };
std::vector<Heard> listen (BmxEngine& e, int samples, int card)
{
    std::vector<Heard> heard;
    int quiet = 1 << 20;
    for (int i = 0; i < samples; ++i)
    {
        e.tick();
        const float v = std::fabs (e.cardValue (card));
        if (v > 0.01f && quiet > 1500)
            heard.push_back ({ i, 0.0f });
        if (v > 0.01f)
            heard.back().loudest = std::max (heard.back().loudest, v);
        quiet = v > 0.01f ? 0 : quiet + 1;
    }
    return heard;
}

void playsAndRecordsPatterns()
{
    auto s = running();
    s.knobs[firstDecay + perc1Card] = 0.25f; // silent again well before the next step
    auto e = make (still());
    e->sequencer().setPattern (0, detail::beat (16, 4, { { perc1Card, "3..c..3...3...1." } }));
    e->setSettings (s);
    const auto heard = listen (*e, 16 * 12000, perc1Card);
    const int steps[] = { 0, 3, 6, 10, 14 };
    CHECK (heard.size() == 5);
    for (size_t i = 0; i < heard.size() && i < 5; ++i)
        CHECK (std::abs (heard[i].sample - heard[0].sample - 12000 * steps[i]) < 120);
    CHECK (heard.size() == 5 && close (heard[1].loudest / heard[0].loudest, 0.25, 0.1) && close (heard[2].loudest, heard[0].loudest, 0.1));

    // Recorded by hand: on the nearest step, with its strength, in the place of the other pads of its card.
    s.recording = true;
    e = make (s);
    e->sequencer().setPattern (0, detail::beat (16, 4, { { snareCard, "..1............." } }));
    render (*e, 2 * 12000 + 1500);
    e->noteOn (38, 1.0f);
    render (*e, 3 * 12000 - 3000);
    e->noteOn (37, 0.4f);
    const auto p = e->sequencer().pattern (0);
    CHECK (stepOf (p, snare3, 2) == Loudness::loud && stepOf (p, snare1, 2) == Loudness::off && stepOf (p, rimshot, 5) == Loudness::soft);
}

void followsTheHost()
{
    auto s = running();
    s.hostSync = true;
    auto e = make (s);
    e->sequencer().setPattern (0, detail::beat (16, 4, { { bassCard, "....3..........." } }));
    int first = -1;
    for (int i = 0; i < 2 * 48000 && first < 0; ++i) // from step 3 of the third bar
    {
        if (i % 1024 == 0)
            e->setHostTransport (8.5 + i / 48000.0, 120.0, true);
        e->tick();
        if (std::fabs (e->cardValue (bassCard)) > 0.01f)
            first = i;
    }
    CHECK (std::abs (first - 24000) < 150);
}

void fillsAndRandom()
{
    auto s = running();
    auto e = make (s);
    e->sequencer().setPattern (0, detail::beat (32, 4, { { cymbalCard, "2...2...2...2...2...2...2...2..." } }));
    render (*e, 8 * 12000 - 6000);
    e->fill();
    int toms = 0;
    float before = 0.0f;
    for (int step = 0; step < 8; ++step)
    {
        float loudest = 0.0f;
        for (int i = 0; i < 12000; ++i)
        {
            e->tick();
            loudest = std::max ({ loudest, std::fabs (e->cardValue (toms1Card)), std::fabs (e->cardValue (toms2Card)), std::fabs (e->cardValue (snareCard)) });
        }
        toms += loudest > 0.05f ? 1 : 0;
        before = loudest;
    }
    CHECK (toms >= 5 && before > 0.0f);
    render (*e, 12000);
    CHECK (! e->isFilling());

    std::uint32_t dice = 12345;
    auto& q = e->sequencer();
    const auto was = q.pattern (6);
    randomiseVoice (q, 6, tom2, dice);
    const auto made = q.pattern (6);
    CHECK (made.hits[tom2] != 0 && made.hits[bass3] == was.hits[bass3]);
    CHECK ((made.hits[tom2] & (made.hits[tom1] | made.hits[tom3])) == 0);
}

// Our own beats: a line for each card once, every line as long as its pattern, and steps that make whole beats.
void beatsAreWellMade()
{
    for (const auto& b : beats)
    {
        const auto& p = b.pattern;
        CHECK (p.length % p.stepsPerQuarter == 0);
        std::uint64_t any = 0;
        for (int v = 0; v < numVoices; ++v)
        {
            any |= p.hits[(size_t) v];
            CHECK (p.hits[(size_t) v] >> p.length == 0 && (p.soft[(size_t) v] & ~p.hits[(size_t) v]) == 0);
            for (int other = v + 1; other < numVoices && cardOf (other) == cardOf (v); ++other)
                CHECK ((p.hits[(size_t) v] & p.hits[(size_t) other]) == 0);
        }
        CHECK ((any & 1) != 0);
    }
}

// ---- For ears and eyes

void writeRaw (const std::string& path, const std::vector<float>& s)
{
    std::ofstream (path, std::ios::binary).write ((const char*) s.data(), (std::streamsize) (s.size() * sizeof (float)));
}

void writeSounds (const std::string& folder)
{
    std::vector<float> all, stereo;
    for (int v = 0; v < numVoices; ++v)
    {
        const auto one = renderHit (v, still(), cardOf (v) == cymbalCard ? 0.9 : 0.4);
        writeRaw (folder + "/" + std::to_string (v) + ".f32", one);
        all.insert (all.end(), one.begin(), one.end());
    }
    writeRaw (folder + "/every-pad.f32", all);

    for (int pattern = 0; pattern < (int) beats.size(); ++pattern)
    {
        auto s = running();
        for (int c = 0; c < numCards; ++c)
            s.knobs[(size_t) (firstPan + c)] = knobSpecs[firstPan + c].defaultValue;
        s.knobs[tempo] = 104.0f;
        auto e = make (s);
        e->sequencer().selectPattern (pattern);
        e->sequencer().rewind();
        for (int i = 0; i < (int) (rate * 60.0 / 104.0 * 8.0); ++i)
        {
            const auto v = e->tick();
            stereo.push_back (v.left);
            stereo.push_back (v.right);
        }
    }
    float loudest = peak (stereo);
    std::printf ("  the beats' loudest peak: %.2f\n", (double) loudest);
    writeRaw (folder + "/beats-stereo.f32", stereo);
}
} // namespace

int main (int argc, char** argv)
{
    std::vector<std::thread> tests;
    for (auto* test : { circuitGivesTheDiagramsFigures, everyPadSoundsAndStops, doesNotDependOnTheRate, pitches, hats, cardsPlayOneSoundAtATime,
                        bitsAndDrive, cuttingASoundOffDoesNotClick, nothingClicksWhenMoved, safeAtEverySetting, notesPlayTheirPads, mixer,
                        playsAndRecordsPatterns, followsTheHost, fillsAndRandom, beatsAreWellMade })
        tests.emplace_back (test);
    for (auto& t : tests)
        t.join();
    if (argc > 1)
        writeSounds (argv[1]);

    std::printf (failures == 0 ? "All BMX engine tests passed\n" : "%d check(s) failed\n", failures.load());
    return failures == 0 ? 0 : 1;
}
