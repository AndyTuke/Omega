#include "Audio/BoomChickEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// The Boom Chick's voices and its sequencer in the engine: what they sound like in numbers, that nothing clicks, what the sockets do.
namespace
{
using namespace omega;
using namespace omega::boomchick;
int failures = 0;
constexpr double rate = 96000.0;

struct Rig
{
    std::unique_ptr<BoomChickEngine> engine = std::make_unique<BoomChickEngine>();
    Settings settings;
    Rig()
    {
        for (int i = 0; i < numKnobs; ++i)
            settings.knobs[(size_t) i] = knobSpecs[i].defaultValue;
        settings.hostSync = settings.run = false;
        update();
        engine->prepare (rate);
    }
    void update() { engine->setSettings (settings); engine->patchBay().resolveIfChanged(); }
    void set (int knob, float v) { settings.knobs[(size_t) knob] = v; update(); }
    void settle() { run (0.05); }
    std::vector<float> run (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * rate));
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::vector<float> hit (int track, double seconds) { engine->play (track); return run (seconds); }
};

double levelOf (const std::vector<float>& x, double from = 0.0, double to = 1.0)
{
    double sum = 0.0;
    const auto a = (size_t) (from * (double) x.size()), b = (size_t) (to * (double) x.size());
    for (size_t i = a; i < b; ++i)
        sum += (double) x[i] * x[i];
    return std::sqrt (sum / (double) std::max<size_t> (1, b - a));
}
// How much of a frequency there is (Goertzel's sum).
double strength (const std::vector<float>& x, double hz, double from = 0.0, double to = 1.0)
{
    double re = 0.0, im = 0.0;
    const auto a = (size_t) (from * (double) x.size()), b = (size_t) (to * (double) x.size());
    for (size_t i = a; i < b; ++i)
    {
        const double w = 6.283185307179586 * hz * (double) i / rate, window = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) (i - a) / (double) (b - a));
        re += window * x[i] * std::cos (w);
        im += window * x[i] * std::sin (w);
    }
    return std::sqrt (re * re + im * im) / (double) (b - a);
}
double pitchOf (const std::vector<float>& x, double from, double to) // by its upward crossings
{
    int crossings = 0;
    size_t first = 0, last = 0;
    for (auto i = (size_t) (from * (double) x.size()) + 1; i < (size_t) (to * (double) x.size()); ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            if (crossings++ == 0)
                first = i;
            last = i;
        }
    return crossings > 1 ? (crossings - 1) * rate / (double) (last - first) : 0.0;
}

void theKick()
{
    Rig r;
    r.set (kickDecay, 0.4f);
    r.set (kickPitch, 60.0f);
    r.set (kickDrive, 0.0f);
    r.settle();
    const auto clean = r.hit (kickTrack, 0.8);
    CHECK (std::fabs (pitchOf (clean, 0.2, 0.8) - 60.0) < 1.5);
    CHECK (pitchOf (clean, 0.0, 0.03) > 90.0 || pitchOf (clean, 0.0, 0.05) > 75.0); // it falls onto its pitch
    CHECK (strength (clean, 180.0, 0.2, 0.7) < 0.03 * strength (clean, 60.0, 0.2, 0.7));
    r.run (2.0);
    r.set (kickDrive, 1.0f);
    r.settle();
    const auto dirty = r.hit (kickTrack, 0.8);
    CHECK (strength (dirty, 180.0, 0.1, 0.5) > 0.15 * strength (dirty, 60.0, 0.1, 0.5));
}

void theSnare()
{
    Rig r;
    const auto ratio = [&] (float tone)
    {
        r.set (snareTone, tone);
        r.settle();
        const auto x = r.hit (snareTrack, 0.25);
        r.run (1.0);
        double high = 0.0;
        for (double hz = 3000.0; hz < 9000.0; hz += 371.0)
            high += strength (x, hz);
        return high / strength (x, 185.0);
    };
    const double dark = ratio (-1.0f), level = ratio (0.0f), bright = ratio (1.0f);
    CHECK (dark < 0.3 * level && bright > 3.0 * level);
    r.set (snareTone, 0.0f);
    r.set (snareNoiseDecay, 0.4f);
    const auto lasting = r.hit (snareTrack, 0.6);
    r.run (2.0);
    r.set (snareNoiseDecay, 0.02f);
    const auto brief = r.hit (snareTrack, 0.6);
    CHECK (levelOf (lasting, 0.6, 1.0) > 20.0 * levelOf (brief, 0.6, 1.0));
}

void theDrums()
{
    for (int d = 0; d < 2; ++d)
    {
        Rig r;
        const int first = d * numDrumKnobs, track = drum1Track + d;
        r.set (drum1FmDepth + first, 0.0f);
        r.set (drum1Sweep + first, 0.0f);
        r.set (drum1Shape + first, 0.0f);
        r.set (drum1Decay + first, 1.0f);
        r.set (drum1Pitch + first, 200.0f);
        r.settle();
        const auto plain = r.hit (track, 0.5);
        CHECK (std::fabs (pitchOf (plain, 0.05, 0.9) - 200.0) < 2.0);
        r.run (6.0);
        r.set (drum1Sweep + first, -1.0f); // to the left: down onto the pitch
        r.settle();
        const auto down = r.hit (track, 2.0);
        CHECK (pitchOf (down, 0.0, 0.03) > 500.0 && std::fabs (pitchOf (down, 0.85, 1.0) - 200.0) < 12.0);
        r.run (6.0);
        r.set (drum1Sweep + first, 1.0f);
        r.settle();
        CHECK (pitchOf (r.hit (track, 0.5), 0.0, 0.3) < 100.0);
        r.run (6.0);
        r.set (drum1Sweep + first, 0.0f);
        r.set (drum1Shape + first, 1.0f);
        r.settle();
        const auto square = r.hit (track, 0.5);
        CHECK (strength (square, 600.0) > 0.25 * strength (square, 200.0) && strength (square, 400.0) < 0.02 * strength (square, 200.0));
        r.run (6.0);
        // Every wave bends it differently.
        r.set (drum1FmDepth + first, 0.8f);
        r.set (drum1FmPitch + first, 90.0f);
        std::vector<double> seen;
        for (int w = 0; w < numFmWaves; ++w)
        {
            r.settings.waves[(size_t) d] = w;
            r.update();
            r.settle();
            seen.push_back (strength (r.hit (track, 0.5), 290.0));
            r.run (6.0);
        }
        for (size_t i = 0; i < seen.size(); ++i)
            for (size_t j = 0; j < i; ++j)
                CHECK (std::fabs (seen[i] - seen[j]) > 1.0e-6);
    }
}

void theHats()
{
    Rig r;
    r.set (openLength, 0.3f);
    r.settle();
    const auto closed = r.hit (closedTrack, 0.4);
    r.run (0.5);
    const auto open = r.hit (openTrack, 0.4);
    CHECK (levelOf (closed, 0.5, 0.7) < 0.02 * levelOf (open, 0.5, 0.7));
    r.run (1.0);
    r.engine->play (openTrack);
    r.run (0.1);
    CHECK (levelOf (r.hit (closedTrack, 0.4), 0.6, 1.0) < 1.0e-3); // cut short
    r.set (hatsFilter, 800.0f);
    r.settle();
    const auto dark = r.hit (openTrack, 0.2);
    r.run (1.0);
    r.set (hatsFilter, 12000.0f);
    r.settle();
    const auto bright = r.hit (openTrack, 0.2);
    CHECK (strength (dark, 1614.8) > 0.0 && levelOf (bright) > 0.2 * levelOf (dark));
}

void newHitsDoNotClick()
{
    Rig r;
    r.set (kickPitch, 45.0f);
    r.set (kickDrive, 0.0f);
    r.set (kickDecay, 0.6f);
    r.settle();
    const auto tick = [&r] { return (double) r.engine->tick(); };
    const double kickClick = tests::retriggerClickDb (rate, tick, [&r] { r.engine->play (kickTrack); });
    r.run (6.0);
    r.set (drum1Pitch, 90.0f);
    r.set (drum1Sweep, 0.0f);
    r.set (drum1Decay, 1.5f);
    r.settle();
    const double drumClick = tests::retriggerClickDb (rate, tick, [&r] { r.engine->play (drum1Track); });
    std::printf ("     a new hit over a sounding one: kick %.1f dB, drum %.1f dB\n", kickClick, drumClick);
    CHECK (kickClick < -45.0 && drumClick < -45.0);
}

void knobsDoNotClick()
{
    // A knob thrown from end to end during a long, dark tone: how loud is what comes above 2 kHz?
    const std::pair<int, int> thrown[] { { kickLevel, kickTrack }, { kickDecay, kickTrack }, { kickPitch, kickTrack }, { drum1Level, drum1Track }, { drum1Pitch, drum1Track }, { drum1Decay, drum1Track },
                                         { volume, drum1Track }, { drum1FmDepth, drum1Track } };
    for (const auto& [knob, track] : thrown)
    {
        Rig r;
        r.set (kickDrive, 0.0f);
        r.set (kickDecay, 1.5f);
        r.set (drum1Decay, 2.0f);
        r.set (drum1Pitch, 80.0f);
        r.set (drum1FmPitch, 3.0f);
        r.set (drum1Sweep, 0.0f);
        r.settle();
        r.engine->play (track);
        tests::ClickFilter filter (rate);
        double click = 0.0, peak = 1.0e-9;
        const auto& spec = knobSpecs[knob];
        for (int i = 0; i < 48000; ++i)
        {
            if (i > 9600 && i % 4801 == 0)
                r.set (knob, i / 4801 % 2 == 0 ? spec.max * (knob == kickPitch || knob == drum1Pitch ? 0.1f : 1.0f) + (knob == kickPitch ? 100.0f : 0.0f) : spec.min + 0.3f * (spec.max - spec.min) * (spec.logarithmic ? 0.1f : 1.0f));
            const double x = r.engine->tick(), over = std::fabs (filter.process (x));
            peak = std::max (peak, std::fabs (x));
            if (i > 9600)
                click = std::max (click, over);
        }
        const double db = 20.0 * std::log10 (click / peak);
        if (db > -45.0)
            std::printf ("     %s: %.1f dB\n", spec.id, db);
        CHECK (db < -40.0);
    }
}

void theSequencerPlaysTheDrums()
{
    Rig r;
    auto& s = r.engine->sequences();
    s.setStep (Tracks::working, kickTrack, 0, { true });
    s.setStep (Tracks::working, snareTrack, 4, { true });
    r.settings.run = true;
    r.update();
    const auto x = r.run (1.0); // at 120: a sixteenth is an eighth of a second
    CHECK (levelOf (x, 0.0, 0.2) > 0.02 && levelOf (x, 0.5, 0.6) > 0.02);
    CHECK (r.engine->takeStruck() == (1u << kickTrack | 1u << snareTrack) && r.engine->takeStruck() == 0);
    r.settings.muted = 1u << kickTrack | 1u << snareTrack;
    r.update();
    r.run (2.0);
    CHECK (r.engine->takeStruck() == 0);
}

void handsAreRecorded()
{
    Rig r;
    r.settings.run = r.settings.recording = true;
    r.update();
    r.run (0.125 * 2.2);
    r.engine->play (drum1Track);
    const auto step = r.engine->sequences().step (Tracks::working, drum1Track, 2);
    CHECK (step.on && std::fabs (step.shift - 0.2f) < 0.02f);
    r.settings.rollHeld = true;
    r.engine->memory().rolls = 3;
    r.update();
    r.run (0.125 * 2.0);
    r.settings.rollHeld = false;
    r.update();
    r.run (0.5);
    const auto rolled = r.engine->sequences().step (Tracks::working, closedTrack, 4);
    CHECK (rolled.on && rolled.rolls == 3);
    CHECK (! r.engine->sequences().step (Tracks::working, closedTrack, 6).on);
}

void theSockets()
{
    Rig r;
    auto& bay = r.engine->patchBay();
    for (int i = inKick; i <= inHats; ++i)
    {
        r.run (4.0);
        bay.setExternal (i, 1);
        bay.resolveIfChanged();
        float own = 0.0f, others = 0.0f;
        for (int n = 0; n < 9600; ++n)
        {
            bay.writeExternal (i, n < 48 ? 1.0f : 0.0f); // half a millisecond of 1 V is enough
            r.engine->tick();
            for (int o = outKick; o <= outHats; ++o)
                (o == i ? own : others) = std::max (o == i ? own : others, std::fabs (bay.readOutput (o)));
        }
        CHECK (own > 0.3f && others < 0.01f);
        bay.setExternal (i, 0);
    }
    CHECK (r.engine->takeStruck() == 0); // MIDI OUT does not send what came in through a socket

    // CLOCK IN sets the pace; CLOCK OUT gives a pulse a step, RESET OUT one a round; RESET IN goes back to step 1.
    auto& s = r.engine->sequences();
    for (int t = 0; t < numTracks; ++t)
        s.setSetting (Tracks::working, t, trackLength, 4);
    s.setStep (Tracks::working, kickTrack, 0, { true });
    r.settings.run = true;
    bay.setExternal (inClock, 1);
    bay.setExternal (inReset, 1);
    r.update();
    int kicks = 0, clocks = 0, resets = 0;
    bool clockWas = false, resetWas = false;
    for (int clock = 0; clock < 14; ++clock)
        for (int n = 0; n < 4800; ++n)
        {
            bay.writeExternal (inClock, n < 480 ? 5.0f : 0.0f);
            bay.writeExternal (inReset, clock == 9 && n > 2400 && n < 2900 ? 5.0f : 0.0f); // steps 1 2 | then from 1 again
            r.engine->tick();
            kicks += (r.engine->takeStruck() & 1u) != 0 ? 1 : 0;
            const bool c = bay.readOutput (outClock) > 2.5f, z = bay.readOutput (outReset) > 2.5f;
            clocks += c && ! clockWas ? 1 : 0;
            resets += z && ! resetWas ? 1 : 0;
            clockWas = c;
            resetWas = z;
        }
    CHECK (kicks == 4 && clocks == 14 && resets == 4); // clocks 0, 4, 8 and 10
}

void theSongs()
{
    Rig r;
    auto& s = r.engine->sequences();
    for (int slot = 0; slot < 2; ++slot)
    {
        for (int t = 0; t < numTracks; ++t)
            s.setSetting (slot, t, trackLength, 4);
        s.setStep (slot, slot, 0, { true });
    }
    auto& m = r.engine->memory();
    m.setPart (3, 0, 0);
    m.setPart (3, 1, 1);
    CHECK (m.songParts (3) == 2 && m.songParts (4) == 0 && m.loops (3));
    r.settings.song = 3;
    r.settings.run = true;
    r.update();
    r.run (0.45);
    CHECK (r.engine->takeStruck() == 1u);
    r.run (0.5);
    CHECK (r.engine->takeStruck() == 2u);
}

void safeAtEverySetting()
{
    std::uint32_t dice = 4711;
    const auto roll = [&] (int below) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (int) (dice % (std::uint32_t) below); };
    Rig r;
    r.settings.run = true;
    float top = 0.0f;
    double sum = 0.0;
    int loud = 0;
    for (int go = 0; go < 5000; ++go)
    {
        auto& s = r.engine->sequences();
        const int track = roll (numTracks), slot = roll (6) == 0 ? roll (Tracks::numSaved) : Tracks::working;
        switch (roll (12))
        {
            case 0: r.engine->play (track); break;
            case 1: case 2: s.setStep (slot, track, roll (64), { roll (3) != 0, (float) (roll (101) - 50) * 0.01f, 1 + roll (8), roll (4) == 0 ? roll (56) : 0 }); break;
            case 3: s.setSetting (slot, track, (TrackSetting) roll (numTrackSettings), roll (65)); break;
            case 4: r.engine->sequencer().load (roll (Tracks::numSaved)); break;
            case 5: r.settings.song = roll (3) == 0 ? roll (numSongs) : -1; break;
            case 6: r.engine->memory().setPart (roll (numSongs), roll (songLength), roll (numSaves + 1) - 1); break;
            case 7: r.settings.recording = roll (2) != 0; r.settings.rollHeld = roll (4) == 0; r.settings.chanceHeld = roll (4) == 0; break;
            case 8: r.settings.run = roll (5) != 0; r.settings.droppedOut = roll (6) == 0; break;
            case 9: r.engine->sequencer().fill ((std::uint32_t) roll (64), roll (2) != 0); r.settings.waves = { roll (numFmWaves), roll (numFmWaves) }; break;
            default: { const int k = roll (numKnobs); r.settings.knobs[(size_t) k] = knobSpecs[k].min + (knobSpecs[k].max - knobSpecs[k].min) * (float) roll (101) * 0.01f; break; }
        }
        r.update();
        for (int i = roll (800); i >= 0; --i)
        {
            const float x = r.engine->tick();
            top = std::max (top, std::fabs (x));
            sum += x;
            loud += std::fabs (x) > 0.001f ? 1 : 0;
        }
    }
    CHECK (std::isfinite (sum) && top <= 1.0f && loud > 300000);
}
} // namespace

int main (int count, char**)
{
    const std::pair<const char*, std::function<void()>> tests[] {
        { "the kick", theKick }, { "the snare", theSnare }, { "the drums", theDrums }, { "the hats", theHats }, { "new hits", newHitsDoNotClick }, { "knobs", knobsDoNotClick },
        { "the sequencer", theSequencerPlaysTheDrums }, { "recording", handsAreRecorded }, { "the sockets", theSockets }, { "songs", theSongs }, { "any setting", safeAtEverySetting } };
    for (const auto& [name, test] : tests)
    {
        const int before = failures;
        test();
        std::printf ("%s %s\n", failures == before ? "ok  " : "FAIL", name);
    }
    if (count > 1) // how loud each drum is, for setting them against one another
        for (int t = 0; t < numTracks; ++t)
        {
            Rig r;
            r.settle();
            const auto x = r.hit (t, 0.3);
            float peak = 0.0f;
            for (const float v : x)
                peak = std::max (peak, std::fabs (v));
            std::printf ("track %d: peak %.2f, level %.1f dB\n", t, peak, 20.0 * std::log10 (levelOf (x)));
        }
    std::printf (failures == 0 ? "all passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
