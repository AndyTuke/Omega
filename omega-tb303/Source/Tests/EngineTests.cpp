// Unit tests for the voice of the bass line machine of 1981, held to the figures its maker and those who measured it give:
// JUCE-free, so a plain executable run by CTest. The sequencer it shares is tested with the later machines.

#include <Audio/BassLineEngine.h>

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>

namespace
{
using namespace omega::bassline;
constexpr double rate = 96000.0;
int failures = 0;

struct Rig
{
    std::unique_ptr<BassLineEngine> engine = std::make_unique<BassLineEngine> (original);
    Settings s;
    explicit Rig (std::initializer_list<std::pair<Knob, float>> knobs = {})
    {
        for (size_t i = 0; i < s.knobs.size(); ++i)
            s.knobs[i] = knobSpecs[i].spec.defaultValue;
        for (size_t i = 0; i < s.choices.size(); ++i)
            s.choices[i] = choiceSpecs[i].initially;
        s.choices[clockSource] = 0;
        for (const auto& [k, v] : knobs)
            s.knobs[k] = v;
        engine->prepare (rate);
        engine->setSettings (s);
        engine->setRunning (false, true);
    }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * rate));
        for (auto& x : out)
            x = engine->tick();
        return out;
    }
};

float peak (const std::vector<float>& s, double from = 0.0, double to = 1.0e9)
{
    float m = 0.0f;
    for (size_t i = (size_t) (from * rate); i < std::min (s.size(), (size_t) std::min (to * rate, 1.0e12)); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double rms (const std::vector<float>& s)
{
    double sum = 0.0;
    for (const float x : s)
        sum += x * x;
    return std::sqrt (sum / (double) s.size());
}

// The filter's envelope falls to a tenth in 0.2 seconds with DECAY down and in 2.5 with it up; an accent takes the shortest.
void envelopeTakesTheMakersTimes()
{
    const auto toATenth = [] (float turned, int velocity)
    {
        Rig rig { { decay, turned } };
        rig.engine->noteOn (36, velocity);
        rig.play (0.004);
        int n = 0;
        while (rig.engine->filterEnvelope() > 0.1f && n < 5 * (int) rate)
        {
            rig.engine->tick();
            ++n;
        }
        return n / rate + 0.004;
    };
    const double least = toATenth (0.0f, 80), most = toATenth (1.0f, 80), accent = toATenth (1.0f, 120);
    std::printf ("  to a tenth: %.3f s to %.3f s, accented %.3f s\n", least, most, accent);
    CHECK (least > 0.14 && least < 0.22);
    CHECK (most > 2.2 && most < 2.7);
    CHECK (std::fabs (accent - least) < 0.01);
}

// Half way up, with full RESONANCE and the least ENV MOD, its filter rings with a period of 2 ms, half a one either way.
void ringsWhereTheMakerSetsIt()
{
    BassLineCircuit voice;
    voice.prepare (rate);
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {};
    knobs[cutoff] = 0.5f;
    knobs[resonance] = 1.0f;
    choices[waveform] = waveSaw;
    std::vector<float> out;
    for (int i = 0; i < (int) (0.6 * rate); ++i)
        out.push_back (voice.tick ({ knobs, choices, true, i == 0 }).filtered);
    std::vector<double> tops; // within the last cycle of the saw but one, clear of the saw's own jump
    const size_t cycle = (size_t) (rate / 65.406), from = out.size() - 2 * cycle;
    for (size_t i = from; i < from + cycle; ++i)
        if (out[i] > out[i - 1] && out[i] >= out[i + 1])
            tops.push_back (1000.0 * (double) (i - from) / rate);
    CHECK (tops.size() >= 5);
    std::vector<double> gaps;
    for (size_t i = 1; i < tops.size(); ++i)
        gaps.push_back (tops[i] - tops[i - 1]);
    std::sort (gaps.begin(), gaps.end());
    const double period = gaps.empty() ? 0.0 : gaps[gaps.size() / 2];
    std::printf ("  rings every %.2f ms, %d times in a cycle\n", period, (int) tops.size());
    CHECK (period > 1.5 && period < 2.5);
}

// Some 4 ms go by before a note is heard, and it goes on for 8 after its gate, then falls away in as many.
void startsAndStopsAsItsGateDoes()
{
    Rig rig { { cutoff, 1.0f }, { volume, 0.7f } };
    rig.play (0.05);
    rig.engine->noteOn (48, 80);
    const auto start = rig.play (0.2);
    CHECK (peak (start, 0.0, 0.0035) < 0.02f * peak (start));
    CHECK (peak (start, 0.0, 0.016) > 0.5f * peak (start));
    rig.engine->noteOff (48);
    const auto end = rig.play (0.05);
    CHECK (peak (end, 0.0, 0.0085) > 0.8f * peak (start, 0.18));
    CHECK (peak (end, 0.017) < 0.02f * peak (start));
}

// A note held for good has run out three to four seconds later.
void aHeldNoteRunsOut()
{
    Rig rig { { cutoff, 1.0f } };
    rig.engine->noteOn (48, 80);
    const auto held = rig.play (4.2);
    CHECK (peak (held, 2.0, 2.2) > 0.05f * peak (held));
    CHECK (peak (held, 4.0) < 0.005f * peak (held));
}

// An accent is louder, and accents in a row open the filter further, more so than one alone.
void accentsAddUp()
{
    Rig rig { { accent, 1.0f }, { resonance, 0.7f }, { cutoff, 0.3f }, { decay, 0.3f } };
    rig.engine->sequencer().memory().patterns[0][0] = readPattern ("C C C! C! C! C! C C C C C C C C C C");
    rig.engine->pressStart();
    std::vector<double> loud, bright;
    for (int i = 0; i < 6; ++i)
    {
        const auto one = rig.play (60.0 / 125.0 / 4.0);
        double high = 0.0;
        omega::tests::ClickFilter f (rate);
        for (const float x : one)
        {
            const double h = f.process (x);
            high += h * h;
        }
        loud.push_back (rms (one));
        bright.push_back (high);
    }
    std::printf ("  loudness %.3f, accented %.3f %.3f %.3f %.3f\n", loud[1], loud[2], loud[3], loud[4], loud[5]);
    CHECK (loud[2] > 1.4 * loud[1]);
    CHECK (bright[4] > 1.15 * bright[2]);
}

// The square is wide on low notes and narrower going up, and about as loud as the saw.
void squareIsAboutAsLoudAsTheSaw()
{
    double level[2];
    for (const int wave : { waveSaw, waveSquare })
    {
        Rig rig { { cutoff, 0.7f }, { resonance, 0.3f } };
        rig.s.choices[waveform] = wave;
        rig.engine->setSettings (rig.s);
        rig.play (0.05);
        rig.engine->noteOn (36, 80);
        level[wave == waveSquare] = rms (rig.play (0.3));
    }
    std::printf ("  square against saw: %.1f dB\n", 20.0 * std::log10 (level[1] / level[0]));
    CHECK (level[1] > 0.5 * level[0] && level[1] < 1.6 * level[0]);
}

void newNoteDoesNotClick()
{
    for (const int velocity : { 80, 120 })
    {
        const auto make = [velocity] (bool again)
        {
            Rig rig { { cutoff, 0.1f }, { resonance, 0.0f }, { Knob::envelope, 0.0f } };
            rig.engine->noteOn (36, velocity);
            auto out = rig.play (0.3);
            if (again)
            {
                rig.engine->noteOff (36);
                rig.engine->noteOn (36, velocity);
            }
            const auto rest = rig.play (0.2);
            out.insert (out.end(), rest.begin(), rest.end());
            return out;
        };
        const auto alone = make (false), again = make (true);
        const auto sharpest = [] (const std::vector<float>& s)
        {
            omega::tests::ClickFilter f (rate);
            double most = 0.0;
            for (size_t i = 0; i < s.size(); ++i)
                if (const double h = std::fabs (f.process (s[i])); i > (size_t) (0.29 * rate))
                    most = std::max (most, h);
            return most;
        };
        std::printf ("  a new note over a sounding one: %.4f, alone %.4f, level %.3f\n", sharpest (again), sharpest (alone), peak (alone));
        CHECK (sharpest (again) < 0.03 * peak (alone) + 2.0 * sharpest (alone));
    }
}

// A cable in SYNC IN takes over from the TEMPO knob: 24 pulses to a beat, so six to a step.
void cableInSyncInIsItsClock()
{
    Rig rig;
    rig.engine->sequencer().memory().patterns[0][0] = readPattern ("C D E F");
    auto& bay = rig.engine->patchBay();
    const int sync = bay.findInput ("sync");
    bay.setExternal (sync, 1);
    bay.resolveIfChanged();
    rig.engine->setSettings (rig.s);
    rig.engine->pressStart();
    int notes = 0;
    bool was = false;
    const int pulse = (int) (rate * 60.0 / 90.0 / 24.0); // 90 beats a minute
    for (int i = 0; i < 48 * pulse; ++i)
    {
        bay.writeExternal (sync, i % pulse < pulse / 2 ? 5.0f : 0.0f);
        rig.engine->tick();
        notes += rig.engine->gateIsOn() && ! was;
        was = rig.engine->gateIsOn();
    }
    std::printf ("  notes in two beats of pulses: %d\n", notes);
    CHECK (notes == 8);
}

// What comes in at MIX IN goes out with the sound.
void mixInIsHeard()
{
    Rig rig;
    auto& bay = rig.engine->patchBay();
    const int mix = bay.findInput ("mixIn");
    bay.setExternal (mix, 1);
    bay.resolveIfChanged();
    bay.writeExternal (mix, 2.0f);
    CHECK (std::fabs (rig.play (0.1).back() - 0.4f) < 0.05f);
}

void survivesAnything()
{
    std::mt19937 dice (303);
    const auto any = [&dice] { return (float) (dice() / 4294967296.0); };
    Rig rig;
    for (int i = 0; i < 400; ++i)
    {
        for (int k = 0; k < numKnobs; ++k)
            rig.s.knobs[(size_t) k] = knobSpecs[k].spec.min + (knobSpecs[k].spec.max - knobSpecs[k].spec.min) * any();
        rig.s.choices[waveform] = any() > 0.5f ? waveSaw : waveSquare;
        rig.engine->setSettings (rig.s);
        any() > 0.4f ? rig.engine->noteOn (24 + (int) (60.0f * any()), (int) (1.0f + 126.0f * any())) : rig.engine->allNotesOff();
        for (const float x : rig.play (0.02))
            if (! std::isfinite (x) || std::fabs (x) > 1.01f)
                return (void) ++failures, (void) std::printf ("  FAILED: %f\n", x);
    }
}
} // namespace

int main()
{
    envelopeTakesTheMakersTimes();
    ringsWhereTheMakerSetsIt();
    startsAndStopsAsItsGateDoes();
    aHeldNoteRunsOut();
    accentsAddUp();
    squareIsAboutAsLoudAsTheSaw();
    newNoteDoesNotClick();
    cableInSyncInIsItsClock();
    mixInIsHeard();
    survivesAnything();
    std::printf (failures == 0 ? "All TB-303 engine tests passed\n" : "%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
