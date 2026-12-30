// Unit tests for the Volca Nubass's valves, filter and envelope, and its note sequencer. Plain executable, run by CTest.

#include "Audio/VolcaNubassEngine.h"

#include <Sequencer/NoteText.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcanubass;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaNubassEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
        engine->prepare (sampleRate);
        update();
    }
    void update() { engine->setSettings (settings); }
    void alone() { settings.knobs[level] = 0.0f; update(); }
    void open() { settings.knobs[cutoff] = 1.0f; settings.knobs[egInt] = settings.knobs[peak] = settings.knobs[drive] = 0.0f; update(); }
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::unique_ptr<VolcaNubassEngine> engine;
    Settings settings;
};

float peakOf (const std::vector<float>& s, size_t from = 0)
{
    float m = 0.0f;
    for (size_t i = from; i < s.size(); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double rms (const std::vector<float>& s, size_t from, size_t count)
{
    double sum = 0.0;
    for (size_t i = from; i < from + count; ++i)
        sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) count);
}
double db (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }

// The pitch, from the shift at which the sound is most like itself.
double pitchOf (const std::vector<float>& s, size_t from, double low, double high, double sampleRate = rate)
{
    const int window = 9600;
    double best = -1.0e9, at = 0.0;
    std::vector<double> like;
    const int first = (int) (sampleRate / high), last = (int) (sampleRate / low);
    for (int lag = first; lag <= last; ++lag)
    {
        double sum = 0.0;
        for (int i = 0; i < window; ++i)
            sum += (double) s[from + (size_t) i] * s[from + (size_t) (i + lag)];
        like.push_back (sum);
        if (sum > best) { best = sum; at = lag; }
    }
    const int i = (int) at - first;
    if (i > 0 && i + 1 < (int) like.size())
        at += 0.5 * (like[(size_t) i - 1] - like[(size_t) i + 1]) / (like[(size_t) i - 1] - 2.0 * like[(size_t) i] + like[(size_t) i + 1]);
    return sampleRate / at;
}
bool near (double a, double b, double cents) { return std::fabs (1200.0 * std::log2 (a / b)) < cents; }

// How much of one frequency there is.
double amountOf (const std::vector<float>& s, size_t from, size_t count, double hz, double sampleRate = rate)
{
    double a = 0.0, b = 0.0;
    for (size_t i = 0; i < count; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) count), t = 6.283185307179586 * hz * (double) i / sampleRate;
        a += w * s[from + i] * std::cos (t);
        b += w * s[from + i] * std::sin (t);
    }
    return 4.0 * std::sqrt (a * a + b * b) / (double) count;
}

// ---- Sound

double hertz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }

void keysAreInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 33, 45, 57 })
        {
            Rig r (sampleRate);
            r.alone();
            r.open();
            r.engine->noteOn (note, 100);
            const auto s = r.play ((int) (0.35 * sampleRate));
            CHECK (near (pitchOf (s, 9600, hertz (note) * 0.8, hertz (note) * 1.25, sampleRate), hertz (note), 8.0));
        }
    Rig r;
    r.alone();
    r.open();
    r.settings.knobs[pitch] = 1.0f; // up an octave
    r.update();
    r.engine->noteOn (33, 100);
    CHECK (near (pitchOf (r.play (40000), 9600, 90.0, 130.0), 110.0, 8.0));
}

// A valve bends the two halves of a wave differently, so a pure tone gains its octave before it gains its third.
void theValveIsAValve()
{
    const auto parts = [] (float volts)
    {
        TubeStage t;
        t.prepare (rate);
        std::vector<float> s;
        for (int i = 0; i < 96000; ++i)
            s.push_back (t.process (volts * (float) std::sin (6.283185307179586 * 100.0 * i / rate)));
        return std::array { amountOf (s, 48000, 48000, 100.0), amountOf (s, 48000, 48000, 200.0), amountOf (s, 48000, 48000, 300.0) };
    };
    const auto quiet = parts (0.1f), loud = parts (4.0f);
    std::printf ("  the valve's octave and third: %.1f, %.1f dB quiet; %.1f, %.1f dB loud\n", db (quiet[1] / quiet[0]), db (quiet[2] / quiet[0]), db (loud[1] / loud[0]), db (loud[2] / loud[0]));
    CHECK (quiet[1] < 0.1 * quiet[0] && quiet[1] > 2.0 * quiet[2]);
    CHECK (loud[1] / loud[0] > 2.0 * quiet[1] / quiet[0] && loud[2] / loud[0] > 2.0 * quiet[2] / quiet[0]);
    CHECK (loud[0] < 40.0 * 0.8 * quiet[0]); // it gives way
}

void theSubIsAnOctaveDown()
{
    const auto play = [] (float levelKnob, float saturationKnob)
    {
        Rig r;
        r.settings.knobs[level] = levelKnob;
        r.settings.knobs[saturation] = saturationKnob;
        r.open();
        r.engine->noteOn (45, 100);
        const auto s = r.play (96000);
        return std::array { amountOf (s, 24000, 72000, 55.0), amountOf (s, 24000, 72000, 110.0), amountOf (s, 24000, 72000, 165.0) };
    };
    const auto without = play (0.0f, 0.4f), soft = play (1.0f, 0.0f), hard = play (1.0f, 1.0f);
    CHECK (without[0] < 0.02 * without[1] && soft[0] > 0.3 * soft[1]);
    CHECK (hard[2] / hard[0] > 1.5 * soft[2] / soft[0]);
}

void theKeyOpensTheAmplifier()
{
    for (const bool holds : { false, true })
    {
        Rig r;
        r.settings.sustain = holds;
        r.settings.knobs[cutoff] = 0.0f;
        r.settings.knobs[egInt] = 1.0f;
        r.settings.knobs[decay] = 0.3f;
        r.settings.knobs[level] = 0.0f;
        r.update();
        r.engine->noteOn (57, 100);
        const auto s = r.play (96000);
        const double first = rms (s, 2000, 4800), later = rms (s, 90000, 4800);
        CHECK (first > 0.02 && (holds ? later > 0.6 * first : later < 0.3 * first));
        r.engine->noteOff (57);
        CHECK (rms (r.play (24000), 19200, 4800) < 1.0e-3);
    }
}

void theLfoGoesWhereItIsSent()
{
    Rig r;
    r.open();
    r.settings.lfoToAmp = r.settings.lfoSquare = r.settings.lfoSync = true;
    r.settings.lfoToCutoff = false;
    r.settings.knobs[lfoInt] = 1.0f;
    r.settings.knobs[lfoRate] = (float) (std::log (4.0 / 0.08) / std::log (500.0)); // 4 Hz
    r.update();
    r.play (5000);
    r.engine->noteOn (45, 100);
    const auto s = r.play (96000);
    CHECK (rms (s, 4000, 4000) > 0.03 && rms (s, 16000, 4000) < 0.02 * rms (s, 4000, 4000) && rms (s, 28000, 4000) > 0.03);
}

void notesDoNotClick()
{
    Rig r;
    r.settings.knobs[cutoff] = 0.38f;
    r.settings.knobs[peak] = 0.1f;
    r.settings.knobs[egInt] = 0.1f;
    r.update();
    int n = 0;
    const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick(); }, [&] { r.engine->noteOn (n % 3 == 0 ? 33 : 38, 100); ++n; });
    std::printf ("  new note: %.1f dB\n", click);
    CHECK (click < -45.0);
}

// Nothing on the panel, however it is set, makes it run away.
void everySettingIsSafe()
{
    std::uint32_t random = 7;
    const auto next = [&] { random = random * 1664525u + 1013904223u; return (float) (random >> 8) / 16777216.0f; };
    Rig r;
    r.settings.lfoToAmp = r.settings.lfoToPitch = true;
    float most = 0.0f;
    bool isFinite = true;
    for (int i = 0; i < 150; ++i)
    {
        for (size_t k = 0; k < r.settings.knobs.size(); ++k)
            if (k != (size_t) tempo && k != (size_t) swing)
                r.settings.knobs[k] = i % 3 == 0 ? std::round (next()) : next();
        r.settings.square = next() > 0.5f;
        r.settings.sustain = next() > 0.5f;
        r.update();
        r.engine->noteOn (20 + (int) (70.0f * next()), 100);
        for (const float s : r.play (3000))
        {
            isFinite = isFinite && std::isfinite (s);
            most = std::max (most, std::fabs (s));
        }
    }
    CHECK (isFinite && most <= 1.0f && most > 0.1f);
}

// ---- The sequence

Rig playing (const char* line, float bpm = 120.0f) // at 120 a step is 12000 samples
{
    Rig r;
    r.alone();
    r.open();
    r.settings.knobs[tempo] = bpm;
    r.engine->sequencer().setLength (0, 64);
    writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, line);
    r.settings.steps.run = true;
    r.update();
    return r;
}

void stepsPlayTheirNotes()
{
    auto r = playing ("A1 . C2 D2 - .");
    std::vector<int> heard;
    r.play (3000);
    for (int i = 0; i < 6; ++i)
    {
        heard.push_back (r.engine->noteSounding());
        r.play (12000);
    }
    CHECK ((heard == std::vector<int> { 33, -1, 36, 38, 38, -1 }));
}

void stepsAreLiftedAndStressed()
{
    auto r = playing ("A2 - - -");
    r.engine->sequencer().setHit (0, twoOctavesRow, 0, true);
    CHECK (near (pitchOf (r.play (40000), 9600, 300.0, 600.0), 440.0, 8.0));

    const auto loudness = [] (int row)
    {
        auto q = playing ("A2 - - -");
        q.settings.knobs[accent] = 1.0f;
        q.update();
        if (row != stepRow)
            q.engine->sequencer().setHit (0, row, 0, true);
        return rms (q.play (40000), 9600, 24000);
    };
    const double plain = loudness (stepRow), half = loudness (halfAccentRow), full = loudness (fullAccentRow);
    std::printf ("  accents: half %.1f dB, full %.1f dB\n", db (half / plain), db (full / plain));
    CHECK (half > 1.1 * plain && full > 1.1 * half);
}

void slidesAreShortOrLong()
{
    const auto pitchAfter = [] (int row)
    {
        auto r = playing ("A2~ A3 - -", 60.0f);
        r.engine->sequencer().setHit (0, row, 0, true);
        const auto s = r.play (24000 + 3000 + 14000);
        return pitchOf (s, 24000 + 3000, 116.0, 260.0);
    };
    const double quick = pitchAfter (shortSlideRow), slow = pitchAfter (longSlideRow);
    std::printf ("  a slide from 110 to 220 Hz, a moment in: short %.0f, long %.0f\n", quick, slow);
    CHECK (quick > slow + 15.0 && slow > 112.0 && quick < 221.0);
}

void playingIsWrittenDown()
{
    auto r = playing ("A1 .");
    r.settings.steps.recording = true;
    r.update();
    r.play (12000 * 4 + 500);
    r.engine->noteOn (50, 100); // on the fifth step, for two and a half
    r.play (30000);
    r.engine->noteOff (50);
    r.play (1000);
    const auto n = r.engine->notes().note (0, 0, 4);
    CHECK (n.note == 50 && std::abs (n.length - 40) <= 1);
}

void longSequencesRememberKnobs()
{
    auto r = playing ("A1 -", 600.0f); // a step is 2400 samples
    for (int step = 48; step < 64; ++step)
        r.engine->motionSequencer().motion().setMove (0, 0, cutoff, step, motionOf (0.0f));
    r.settings.knobs[cutoff] = 0.8f;
    r.update();
    const auto s = r.play (2400 * 64);
    const double open = rms (s, 2400 * 46, 2000), shut = rms (s, 2400 * 63, 2000);
    std::printf ("  step 47 at %.3f, step 64 with its cutoff shut at %.3f\n", open, shut);
    CHECK (open > 3.0 * shut);
}

// SHIFT carries a step's note, its marks and its knobs round the end of the sequence together.
void shiftingMovesEverything()
{
    auto r = playing ("A1 .");
    auto& steps = r.engine->motionSequencer();
    r.engine->sequencer().setHit (0, octaveRow, 0, true);
    steps.motion().setMove (0, 0, cutoff, 0, 99);
    const auto before = r.engine->sequencer().pattern (0);
    steps.shiftPattern (0, -1);
    const auto p = r.engine->sequencer().pattern (0);
    CHECK ((p.hits[octaveRow] >> 63 & 1) != 0 && r.engine->notes().note (0, 0, 63).note == 33 && steps.motion().move (0, 0, cutoff, 63) == 99);
    steps.shiftPattern (0, 1);
    CHECK (r.engine->sequencer().pattern (0) == before && r.engine->notes().note (0, 0, 0).note == 33);
}
} // namespace

int main()
{
    keysAreInTune();
    theValveIsAValve();
    theSubIsAnOctaveDown();
    theKeyOpensTheAmplifier();
    theLfoGoesWhereItIsSent();
    notesDoNotClick();
    everySettingIsSafe();
    stepsPlayTheirNotes();
    stepsAreLiftedAndStressed();
    slidesAreShortOrLong();
    playingIsWrittenDown();
    longSequencesRememberKnobs();
    shiftingMovesEverything();
    if (failures == 0)
        std::printf ("All Volca Nubass engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
