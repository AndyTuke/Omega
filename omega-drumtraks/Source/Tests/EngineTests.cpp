// The Drumtraks' circuit, recordings, memory, player, keys and recorder, without a window or a host.
#include "Audio/DrumtraksEngine.h"
#include "Sequencer/DrumtraksPatterns.h"

#include <Sequencer/Random.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <memory>
#include <string>
#include <vector>

using namespace omega::drumtraks;

namespace
{
int failures = 0;
constexpr double rate = 96000.0;

Settings plain()
{
    Settings s;
    s.hostSync = false;
    s.knobs[tempo] = 120.0f;
    return s;
}

struct Rig
{
    std::unique_ptr<DrumtraksEngine> owner = std::make_unique<DrumtraksEngine>();
    DrumtraksEngine& engine = *owner;
    double sampleRate;
    Settings settings;
    explicit Rig (const Settings& s = plain(), bool empty = true, double r = rate) : sampleRate (r), settings (s)
    {
        engine.setSettings (s);
        engine.prepare (r);
        if (empty)
            engine.setMemory (Memory {});
    }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine.tick();
        return out;
    }
    void set (int knob, float to) { settings.knobs[(size_t) knob] = to; engine.setSettings (settings); }
    void key (int k, bool together = false) { engine.pressKey ((Key) k, together); play (0.002); engine.releaseKey ((Key) k); }
    void keys (std::initializer_list<int> all) { for (const int k : all) key (k); }
    void drum (int d, bool accent = false) { key (keyOf (d), accent); }
    // Presses SELECT until just this function is lit.
    void to (Function f) { for (int i = 0; i < 12 && engine.lamps() != lampsOf (f); ++i) key (isOfSongs (f) ? keySongs : keyPatterns); CHECK (engine.lamps() == lampsOf (f)); }
    std::string shows() const { const auto d = engine.display(); return { d.begin(), d.end() }; }
    const Memory& memory() const { return engine.memory(); }
    bool sounds (int channel) const { return std::fabs (engine.channelValue (channel)) > 1.0e-4f; }
};

double loudness (const std::vector<float>& x)
{
    double sum = 0.0;
    for (float v : x)
        sum += (double) v * v;
    return std::sqrt (sum / (double) x.size());
}
double decibels (double ratio) { return 20.0 * std::log10 (std::max (ratio, 1.0e-12)); }
// Until the sound is 40 dB below its loudest, by the ten-millisecond peaks.
double length (const std::vector<float>& x)
{
    const size_t part = (size_t) (0.01 * rate);
    std::vector<float> peaks;
    for (size_t i = 0; i < x.size(); i += part)
    {
        float top = 0.0f;
        for (size_t j = i; j < std::min (x.size(), i + part); ++j)
            top = std::max (top, std::fabs (x[j]));
        peaks.push_back (top);
    }
    const float most = *std::max_element (peaks.begin(), peaks.end());
    size_t last = 0;
    for (size_t i = 0; i < peaks.size(); ++i)
        if (peaks[i] > 0.01f * most)
            last = i;
    return 0.01 * (double) (last + 1);
}

// ---- The circuit and the sounds --------------------------------------------------------------------------------------------

void clocksAreTheCircuits()
{
    for (int d = 0; d < numDrums; ++d)
    {
        CHECK (std::fabs (circuit::drumClockHz (d, 0) / circuit::spans[d].slowest - 1.0) < 0.01);
        CHECK (std::fabs (circuit::drumClockHz (d, 15) / circuit::spans[d].fastest - 1.0) < 0.01);
        for (int t = 1; t < 16; ++t)
            CHECK (circuit::drumClockHz (d, t) > circuit::drumClockHz (d, t - 1));
    }
    // The bass timer by hand: 5 V lifts the control pin to 4.10 V, so 13k charges 3.9 nF in 60.2 us.
    CHECK (std::fabs (circuit::clockHz (circuit::timers[0], 5.0) - 15900.0) < 300.0);
}

void drumsLastAsLongAsTheOriginals()
{
    // At the slowest tuning, in seconds, after measurements of the original (to 40 dB down).
    const double lengths[numDrums] = { 0.17, 0.235, 0.145, 1.2, 1.2, 3.0, 2.8, 0.12, 0.33, 0.36, 0.365, 0.18, 0.17 };
    for (int d = 0; d < numDrums; ++d)
    {
        Rig rig;
        rig.set (firstTuning + d, 0.0f);
        rig.engine.pressKey (keyOf (d), false);
        const double got = length (rig.play (4.5));
        std::printf ("  %-16s %.2f s (%.2f)\n", drumNames[d], got, lengths[d]);
        CHECK (got > 0.6 * lengths[d] && got < 1.6 * lengths[d]);
    }
}

void accentIsLouder()
{
    for (int d = 0; d < numDrums; ++d)
    {
        const auto hit = [d] (bool accent)
        {
            Rig rig;
            rig.set (volume, 0.3f);
            rig.set (firstVolume + d, 15.0f);
            rig.engine.pressKey (keyOf (d), accent);
            return loudness (rig.play (0.15));
        };
        const double more = decibels (hit (true) / hit (false));
        CHECK (more > 2.0 && more < 4.0);
    }
    CHECK (circuit::unitsFor (15, true, 15) == 245 && circuit::unitsFor (0, true, 0) == 0 && circuit::unitsFor (4, false, -9) == 0);
}

void oneDrumAChannel()
{
    Rig rig;
    rig.engine.pressKey (keyOf (openHat), false);
    rig.play (0.05);
    rig.engine.pressKey (keyOf (closedHat), false);
    rig.play (0.25);
    CHECK (! rig.sounds (4)); // the closed one cut the open one short
    rig.engine.pressKey (keyOf (bass), false);
    rig.engine.pressKey (keyOf (snare), false);
    rig.play (0.01);
    CHECK (rig.sounds (0) && rig.sounds (1));
}

void newHitsDoNotClick()
{
    // The stick is bright by itself: a hit over a ringing tom is no brighter than one out of silence.
    Rig rig;
    rig.set (firstTuning + (int) tom1, 0.0f);
    rig.set (volume, 0.4f);
    omega::tests::ClickFilter filter (rate);
    double stick = 0.0, peak = 1.0e-9;
    rig.engine.pressKey (keyOf (tom1), false);
    for (const float v : rig.play (0.3))
    {
        stick = std::max (stick, std::fabs (filter.process (v)));
        peak = std::max (peak, (double) std::fabs (v));
    }
    const double click = omega::tests::retriggerClickDb (rate, [&] { return (double) rig.engine.tick(); }, [&] { rig.engine.pressKey (keyOf (tom1), false); });
    std::printf ("  tom: stick %.1f dB, retrigger %.1f dB\n", decibels (stick / peak), click);
    CHECK (click < decibels (stick / peak) + 1.5);
}

void staysInRange()
{
    Rig rig (plain(), false);
    for (int d = 0; d < numDrums; ++d)
        rig.set (firstVolume + d, 15.0f);
    rig.set (volume, 1.0f);
    for (int i = 0; i < 40; ++i)
    {
        for (int d = 0; d < numDrums; ++d)
            rig.engine.pressKey (keyOf (d), true);
        for (const float v : rig.play (0.05))
            CHECK (std::isfinite (v) && std::fabs (v) <= 1.0f);
    }
}

// ---- The keys, by the manual -----------------------------------------------------------------------------------------------

void recordsAPattern()
{
    Rig rig;
    rig.keys ({ 8, 8 });
    CHECK (rig.shows() == "  88" && rig.memory().pattern == 88);
    rig.key (keyPatterns);
    CHECK (rig.engine.lamps() == 1u << recordMode);
    rig.key (keyRun);
    CHECK (rig.engine.isRecording());
    rig.drum (bass); // at once: on the first beat
    rig.play (0.49);
    rig.drum (snare, true); // a beat later, a little early
    rig.play (1.6);
    const auto& m = rig.memory();
    CHECK (m.patterns[88].count == 2);
    CHECK (m.hits[0].drum == bass && m.hits[0].tick == 0 && ! m.hits[0].is (Hit::accented));
    CHECK (m.hits[1].drum == snare && m.hits[1].tick == 24 && m.hits[1].is (Hit::accented));
    rig.key (keyRun);
    CHECK (! rig.engine.isPlaying() && rig.engine.lamps() == 1u << patternNumber); // back by itself
}

void errorCorrectAndErase()
{
    Rig rig;
    rig.key (keyPatterns);
    rig.key (keyRun);
    rig.key (keyPatterns);
    CHECK (rig.shows() == "  Er");
    rig.key (keyPatterns);
    CHECK (rig.shows() == "1-16" && rig.engine.lamps() == (1u << recordMode | 1u << errorCorrect));
    rig.keys ({ keyLess, keyLess, keyLess });
    CHECK (rig.shows() == "1-06");
    rig.key (keyLess);
    CHECK (rig.shows() == "1-04");
    rig.play (0.64 - 0.018); // 1.3 beats in: goes to the second
    rig.drum (cowbell);
    CHECK (rig.memory().patterns[0].count == 1 && rig.memory().hits[0].tick == 24);
    for (int i = 0; i < 9; ++i)
        rig.key (keyMore);
    CHECK (rig.shows() == "1-96");
    rig.drum (bass);
    CHECK (rig.memory().patterns[0].count == 2 && rig.memory().hits[1].tick > 30 && rig.memory().hits[1].tick < 36);

    // ERASE INSTRUMENT is two further on; the key makes no sound and takes its drum out as the pattern comes round.
    rig.keys ({ keyPatterns, keyPatterns });
    CHECK (rig.shows() == "  Er");
    rig.engine.pressKey (keyOf (cowbell), false);
    rig.play (2.1);
    rig.engine.releaseKey (keyOf (cowbell));
    CHECK (rig.memory().patterns[0].count == 1 && rig.memory().hits[0].drum == bass);
}

void playedHitsSoundOnce()
{
    // A hit just before its place is written there, and must not sound again when the place comes.
    Rig recorded, heard;
    recorded.key (keyPatterns);
    recorded.set (metronome, 0.0f);
    for (auto* rig : { &recorded, &heard })
    {
        rig->key (keyRun);
        rig->play (0.47);
        rig->engine.pressKey (keyOf (rim), false); // 0.03 s early
    }
    bool same = true;
    for (int i = 0; i < (int) (0.9 * rate); ++i)
    {
        recorded.engine.tick();
        heard.engine.tick();
        same = same && recorded.engine.channelValue (1) == heard.engine.channelValue (1);
    }
    CHECK (same && recorded.memory().patterns[0].count == 1 && recorded.memory().hits[0].tick == 24);
    bool again = false;
    for (int i = 0; i < (int) (1.5 * rate); ++i)
    {
        recorded.engine.tick();
        again = again || recorded.sounds (1);
    }
    CHECK (again); // on the next time round it does
}

void patternSettings()
{
    Rig rig;
    rig.to (swingPercent);
    CHECK (rig.shows() == "  50");
    rig.keys ({ keyMore, keyMore, keyMore, keyMore });
    CHECK (rig.shows() == "  66");
    rig.to (timeSignature);
    CHECK (rig.shows() == "0404");
    rig.keys ({ 0, 3 });
    CHECK (rig.shows() == "0304" && rig.memory().patterns[0].ticks == 72);
    rig.key (keyMore);
    rig.key (keyMore);
    CHECK (rig.shows() == "0308" && rig.memory().patterns[0].ticks == 36);
    rig.to (numMeasures);
    rig.keys ({ 1, 2 });
    CHECK (rig.shows() == "  12" && rig.memory().patterns[0].ticks == 12 * 36);
    rig.to (swingPercent);
    rig.key (keyMore);
    CHECK (rig.shows() == "  66"); // none without quarter notes
    rig.to (patternNumber);
    CHECK (rig.shows() == "  00");

    // Not once something is recorded.
    Rig full (plain(), false);
    full.to (timeSignature);
    full.keys ({ 0, 3, keyMore });
    CHECK (full.shows() == "0404");
    full.to (erasePattern);
    CHECK (full.shows() == "    ");
    full.key (1);
    CHECK (full.shows() == "  1 ");
    full.key (2);
    CHECK (full.shows() == "  12" && full.memory().isEmpty (12) && full.engine.lamps() == 1u << patternNumber);
}

void swingMovesTheOffBeat()
{
    Pattern p;
    const std::uint32_t middles[] = { 12, 13, 14, 15, 16, 17 };
    for (int s = 0; s < numSwings; ++s)
    {
        p.swing = (std::uint8_t) s;
        CHECK (swungTick (p, 24) == 24 && swungTick (p, 36) == 24 + middles[s]);
        CHECK ((int) std::lround (swungTick (p, 12) * 100.0 / 24.0 - 0.45) / 2 * 2 == swings[s]);
        for (std::uint32_t t = 1; t < 96; ++t)
            CHECK (swungTick (p, t) >= swungTick (p, t - 1) && swungTick (p, t) < 96);
    }
    p.beatValue = 3; // eighths
    CHECK (swungTick (p, 12) == 12);
}

void programsVolumeAndTuning()
{
    Rig rig;
    rig.set (firstVolume + (int) snare, 9.0f);
    CHECK (rig.shows().substr (0, 2) == "09");
    rig.set (firstTuning + (int) snare, 3.0f);
    rig.key (keyPatterns); // RECORD MODE, standing still
    rig.drum (snare);
    rig.set (firstVolume + (int) snare, 15.0f);
    rig.key (keyRun);
    rig.drum (snare);
    rig.drum (bass);
    const auto& m = rig.memory();
    CHECK (m.hits[0].drum == snare && m.hits[0].is (Hit::programmed) && m.hits[0].volume == 15 && m.hits[0].tuning == 3);
    CHECK (m.hits[1].drum == bass && ! m.hits[1].is (Hit::programmed));
    rig.key (keyRun);
    rig.key (keyPatterns);
    rig.set (firstTuning + (int) bass, 11.0f);
    rig.drum (bass); // what is there already takes them
    CHECK (rig.memory().hits[1].is (Hit::programmed) && rig.memory().hits[1].tuning == 11);

    // MIDI brings its velocity as the volume.
    rig.key (keyRun);
    rig.engine.noteOn (56, 0.5f);
    rig.play (0.01);
    bool found = false;
    for (int i = 0; i < rig.memory().numHits(); ++i)
        found = found || (rig.memory().hits[(size_t) i].drum == cowbell && rig.memory().hits[(size_t) i].volume == 8);
    CHECK (found);
}

void copiesAndAppends()
{
    Rig rig (plain(), false);
    const auto before = rig.memory().patterns[6];
    rig.keys ({ 0, 6 });
    rig.to (copyPattern);
    rig.keys ({ 4, 3 });
    CHECK (rig.shows() == "  43" && rig.memory().patterns[43].count == before.count && rig.memory().patterns[43].swing == before.swing);
    rig.keys ({ 0, 1 });
    rig.to (copyPattern);
    rig.keys ({ 4, 3 });
    const auto& p = rig.memory().patterns[43];
    CHECK (p.ticks == before.ticks + 96 && p.measures == 3 && p.count == before.count + rig.memory().patterns[1].count);
    const int first = rig.memory().firstHit (43);
    for (int i = 1; i < p.count; ++i)
        CHECK (rig.memory().hits[(size_t) (first + i)].tick >= rig.memory().hits[(size_t) (first + i - 1)].tick);
    rig.to (copyPattern); // behind itself
    rig.keys ({ 4, 3 });
    CHECK (rig.memory().patterns[43].ticks == 2 * (before.ticks + 96));
    auto m = rig.memory();
    CHECK (m.append (43, 2) && m.patterns[2].ticks == 96 + 2 * (before.ticks + 96)); // from a later one to an earlier
    const int second = m.firstHit (2) + rig.memory().patterns[2].count;
    CHECK (m.hits[(size_t) second].tick >= 96);
    CHECK (m.repair());
}

void buildsSongs()
{
    // The manual's page 5-3: song 45, AABA.
    Rig rig (plain(), false);
    for (const int p : { 32, 17, 66, 24 }) // patterns to play
    {
        rig.keys ({ 0, 0 });
        rig.to (copyPattern);
        rig.keys ({ p / 10, p % 10 });
    }
    rig.key (keySongs);
    CHECK (rig.engine.lamps() == 1u << songNumber && rig.shows() == "00  ");
    rig.keys ({ 4, 5 });
    rig.to (buildSong);
    CHECK (rig.shows() == "45  ");
    rig.key (keyEnter);
    CHECK (rig.engine.lamps() == (1u << buildSong | 1u << buildPattern) && rig.shows() == "00 E");
    rig.keys ({ 3, 2 });
    CHECK (rig.shows() == "0032");
    rig.key (keyEnter);
    CHECK (rig.shows() == "01 E");
    rig.keys ({ 3, 2, keyEnter, 1, 7, keyEnter, 3, 2, keyEnter });
    CHECK (rig.shows() == "04 E");
    rig.key (keyEnter);
    CHECK (rig.shows() == "45  " && rig.engine.lamps() == 1u << songNumber && rig.memory().songs[45].count == 4);

    // 7-2 and 7-3: edit to ABAB, put 66 in the middle, take it out again.
    rig.to (buildSong);
    rig.keys ({ keyEnter, keyMore, 1, 7, keyEnter, 3, 2, keyEnter, 1, 7, keyEnter });
    CHECK (rig.shows() == "04 E");
    rig.keys ({ keyLess, keyLess });
    rig.to (insertStep);
    CHECK (rig.shows() == "0232");
    rig.key (keyEnter);
    CHECK (rig.shows() == "02  " && rig.memory().songs[45].count == 5);
    rig.keys ({ 6, 6 });
    CHECK (rig.shows() == "0266");
    rig.key (keyEnter);
    CHECK (rig.shows() == "0332");
    rig.key (keyLess);
    rig.to (deleteStep);
    CHECK (rig.shows() == "0266");
    rig.key (keyEnter);
    CHECK (rig.shows() == "0232" && rig.memory().songs[45].count == 4);

    // 7-7 and 7-10: a change of volume, and one of tempo.
    rig.to (insertStep);
    rig.key (keyEnter);
    rig.to (buildVolume);
    CHECK (rig.shows() == "U]00");
    rig.keys ({ keyMore, keyLess, keyLess, keyLess });
    CHECK (rig.shows() == "U[02");
    rig.key (keyEnter);
    CHECK (rig.shows() == "0332");
    rig.key (keyLess);
    CHECK (rig.shows() == "02U ");
    rig.keys ({ keyMore, keyMore, keyMore });
    CHECK (rig.shows() == "05 E");
    rig.keys ({ 2, 4, keyEnter });
    rig.key (keyLess);
    rig.to (insertStep);
    rig.key (keyEnter);
    rig.to (buildTempo);
    CHECK (rig.shows() == "T]00");
    rig.keys ({ keyMore, keyMore, keyMore, keyMore });
    CHECK (rig.shows() == "T]04");
    rig.key (keyEnter);
    CHECK (rig.shows() == "0624");
    const auto& s = rig.memory().songs[45];
    CHECK (s.count == 7 && s.steps[2].change() == -2 && s.steps[2].kind() == Step::Kind::volume && s.steps[5].change() == 4 && s.steps[5].kind() == Step::Kind::tempo);

    // 7-8: the tempo it begins at.
    for (int i = 0; i < 6; ++i)
        rig.key (keyLess);
    rig.to (buildTempo);
    CHECK (rig.shows() == "T000" && rig.engine.setsSongTempo());
    rig.key (keyFaster);
    CHECK (rig.shows() == "T120");
    rig.key (keyFaster);
    CHECK (rig.shows() == "T122");
    rig.key (0);
    CHECK (rig.shows() == "T000");
    rig.key (keyEnter);
    rig.key (keyEnter);
    CHECK (rig.shows() == "45  ");

    // Half a number and ENTER leaves the song as it was.
    rig.to (buildSong);
    rig.keys ({ keyEnter, 9, keyEnter });
    CHECK (rig.memory().songs[45].steps[0].pattern() == 32 && rig.engine.lamps() == 1u << songNumber);

    // Copied, appended to itself, erased.
    rig.to (copySong);
    rig.keys ({ 7, 3 });
    CHECK (rig.shows() == "73  " && rig.memory().songs[73].count == 7);
    rig.to (copySong);
    rig.keys ({ 7, 3 });
    CHECK (rig.memory().songs[73].count == 14);
    rig.to (eraseSong);
    rig.keys ({ 7, 3 });
    CHECK (rig.memory().isEmptySong (73) && rig.shows() == "73  ");
}

// ---- Playing ---------------------------------------------------------------------------------------------------------------

void playsInTime()
{
    Rig rig (plain(), false);
    rig.keys ({ 1, 5 }); // one bass drum a bar
    rig.engine.pressKey (keyRun, false);
    CHECK (rig.engine.isPlaying());
    int hits = 0, last = 0, gap = 0;
    bool was = false;
    for (int i = 0; i < (int) (4.5 * rate); ++i)
    {
        rig.engine.tick();
        const bool on = rig.sounds (0);
        if (on && ! was)
        {
            gap = i - last;
            last = i;
            ++hits;
        }
        was = on || (i - last < 48000 && hits > 0);
    }
    CHECK (hits == 3 && std::abs (gap - 192000) < 200);
    rig.engine.releaseKey (keyRun);
    rig.key (keyRun);
    CHECK (! rig.engine.isPlaying());
    rig.keys ({ 5, 0, keyRun }); // an empty one
    CHECK (! rig.engine.isPlaying());
}

void cuesPatterns()
{
    Rig rig (plain(), false);
    rig.key (keyRun);
    rig.play (0.5);
    rig.keys ({ 0, 4 });
    CHECK (rig.engine.song().pattern() == 0 && rig.shows() == "  04");
    rig.play (1.6);
    CHECK (rig.engine.song().pattern() == 4);
    rig.keys ({ 9, 9 }); // stops at the end
    rig.play (1.0);
    CHECK (rig.engine.isPlaying());
    rig.play (1.2);
    CHECK (! rig.engine.isPlaying());
}

Memory changingSong()
{
    auto m = startingMemory();
    m.playsSong = 1;
    m.songs[0] = {};
    const Step steps[] = { Step::ofPattern (0), Step::ofChange (Step::Kind::volume, -3), Step {}, Step::ofPattern (1), Step::ofChange (Step::Kind::tempo, 9) };
    for (const auto& s : steps)
        m.songs[0].steps[m.songs[0].count++] = s;
    m.songs[0].initialTempo = (std::uint8_t) (nearestTempo (105) + 1);
    return m;
}

void playsSongs()
{
    Rig rig;
    rig.engine.setMemory (changingSong());
    rig.engine.pressKey (keyRun, false);
    rig.play (0.1);
    CHECK (rig.engine.tempoNow() == 105 && rig.shows() == "0000" && rig.engine.song().volumeChange() == 0);
    rig.play (4 * 60.0 / 105);
    CHECK (rig.shows() == "0301" && rig.engine.song().volumeChange() == -3);
    rig.play (4 * 60.0 / 105);
    CHECK (rig.shows() == "0000" && rig.engine.tempoNow() == 125 && rig.engine.song().volumeChange() == -3); // the manual's example: nine up from 105
    rig.play (8 * 60.0 / 125 + 0.1);
    CHECK (rig.engine.song().volumeChange() == -6);
    rig.keys ({ 9, 9 });
    rig.play (5.0);
    CHECK (! rig.engine.isPlaying()); // at the end of the song
    rig.engine.releaseKey (keyRun);

    // A song of changes only, or that ends on an empty pattern, comes to an end.
    Memory m = changingSong();
    m.songs[0].steps[m.songs[0].count++] = Step::ofPattern (alwaysEmpty);
    rig.engine.setMemory (m);
    rig.key (keyRun);
    rig.play (6.0);
    CHECK (! rig.engine.isPlaying());
    m.songs[0].count = 1;
    m.songs[0].steps[0] = Step::ofChange (Step::Kind::volume, 2);
    rig.engine.setMemory (m);
    rig.key (keyRun);
    CHECK (! rig.engine.isPlaying());
}

void followsTheHost()
{
    auto s = plain();
    s.hostSync = true;
    Rig rig (s);
    rig.engine.setMemory (changingSong());
    const auto at = [&] (double ppq)
    {
        rig.engine.setRunning (true, false);
        rig.engine.setHostTransport (ppq, 120.0, false);
        rig.play (0.01);
        rig.engine.setRunning (true, true);
        rig.engine.setHostTransport (ppq, 120.0, true);
        rig.play (0.03);
    };
    at (0.0);
    CHECK (rig.engine.song().pattern() == 0 && rig.engine.song().tick() <= 1 && rig.engine.tempoNow() == 120);
    at (5.0);
    CHECK (rig.engine.song().pattern() == 1 && rig.engine.song().tick() >= 24 && rig.engine.song().tick() <= 26);
    at (18.0);
    CHECK (rig.engine.song().pattern() == 0 && rig.engine.song().volumeChange() == -6);
    at (80000.0);
    CHECK (rig.engine.song().pattern() == 0 && rig.engine.song().tick() <= 1 && rig.engine.song().volumeChange() == -15);

    // Recorded as the song plays; a pattern chosen after an empty one starts with the song.
    rig.key (keyPatterns);
    rig.keys ({ 7, 7 });
    at (4.0);
    CHECK (! rig.engine.isPlaying());
    rig.keys ({ 0, 3 });
    rig.engine.setHostTransport (4.2, 120.0, true);
    rig.play (0.05);
    CHECK (rig.engine.isPlaying() && rig.engine.song().pattern() == 3);

    // An empty one begins as soon as it is to be recorded.
    rig.keys ({ 7, 7 });
    at (4.0);
    CHECK (! rig.engine.isPlaying());
    rig.to (recordMode);
    rig.engine.setHostTransport (4.5, 120.0, true);
    rig.play (0.05);
    CHECK (rig.engine.isRecording() && rig.engine.song().pattern() == 77);

    // While SLOWER or FASTER is down, the display is the tempo.
    rig.engine.pressKey (keySlower, false);
    CHECK (rig.shows() == "T120");
    rig.engine.releaseKey (keySlower);
    CHECK (rig.shows() != "T120");
}

void midiClockPlaysIt()
{
    Rig rig (plain(), false);
    rig.engine.setRunning (true, true);
    rig.engine.midiStart();
    for (int i = 0; i < 97; ++i)
    {
        rig.engine.midiClockPulse();
        rig.play (0.01);
    }
    CHECK (rig.engine.song().tick() == 0 && rig.engine.song().pattern() == 0); // 96 pulses a bar, and round again
    const auto pulses = [&] (int n)
    {
        for (int i = 0; i < n; ++i)
        {
            rig.engine.midiClockPulse();
            rig.play (0.01);
        }
        return (int) rig.engine.song().tick();
    };
    CHECK (pulses (30) == 30);
    rig.engine.midiStop();
    CHECK (pulses (10) == 30);
    rig.engine.midiContinue();
    CHECK (pulses (1) == 31);
    rig.engine.midiStop();
    rig.engine.midiStart();
    CHECK (pulses (1) == 0);
}

void memoryHoldsWhatItShould()
{
    Memory m;
    m.patterns[0].measures = 99;
    m.patterns[0].measure();
    int written = 0;
    for (std::uint32_t t = 0; t < 99 * 96; ++t)
    {
        Hit h;
        h.tick = t;
        if (! m.write (0, h))
            break;
        ++written;
    }
    CHECK (written >= 3288 && written <= 3289 && m.isFull() && m.percentLeft() == 0);
    CHECK (! m.append (0, 1));
    m.erase (0);
    CHECK (m.numHits() == 0 && m.percentLeft() == 99);

    Rig rig (plain(), false);
    rig.engine.pressKey (keyMore, true); // both arrows
    CHECK (rig.shows().substr (0, 2) >= "70" && rig.shows().substr (2) == "00");
    rig.engine.releaseKey (keyMore);
    CHECK (rig.shows() == "  00");

    auto broken = startingMemory();
    broken.hits[3].drum = 200;
    broken.hits[5].tick = 99999;
    broken.pattern = 255;
    broken.songs[4].count = 255;
    broken.songs[4].initialTempo = 200;
    broken.patterns[2].ticks = 0;
    broken.patterns[2].swing = broken.patterns[2].beatValue = broken.patterns[2].correction = 255;
    CHECK (broken.repair() && broken.hits[3].drum < numDrums && broken.pattern == 99 && broken.songs[4].count == maxSteps);
    CHECK (broken.patterns[2].ticks > 0 && broken.patterns[2].swing < numSwings && broken.patterns[2].beatValue < numBeatValues && broken.patterns[2].correction < numCorrections && broken.songs[4].initialTempo <= numTempos);
    broken.patterns[3].count = 60000;
    CHECK (! broken.repair());
}

void anyKeysAtAll()
{
    omega::Random rng;
    rng.setState (400);
    for (int round = 0; round < 6; ++round)
    {
        auto s = plain();
        s.knobs[tempo] = 250.0f;
        Rig rig (s, round % 2 == 0, 32000.0);
        for (int i = 0; i < 4000; ++i)
        {
            const int k = (int) (rng.nextUnit() * (float) numKeys * 0.9999f);
            rig.engine.pressKey ((Key) k, rng.nextUnit() < 0.1f);
            if (rng.nextUnit() < 0.9f)
                rig.engine.releaseKey ((Key) k);
            if (rng.nextUnit() < 0.2f)
                rig.engine.noteOn ((int) (rng.nextUnit() * 127.0f), rng.nextUnit());
            for (int n = 0; n < 60; ++n)
                CHECK (std::isfinite (rig.engine.tick()));
            rig.engine.display();
        }
        auto m = rig.memory();
        CHECK (m.numHits() <= Memory::capacity);
        for (int p = 0, first = 0; p < numPatterns; first += m.patterns[(size_t) p++].count)
            for (int h = 0; h < m.patterns[(size_t) p].count; ++h)
                CHECK (m.hits[(size_t) (first + h)].tick < m.patterns[(size_t) p].ticks && m.hits[(size_t) (first + h)].drum < numDrums);
    }
}
} // namespace

int main()
{
    for (auto* test : { clocksAreTheCircuits, drumsLastAsLongAsTheOriginals, accentIsLouder, oneDrumAChannel, newHitsDoNotClick, staysInRange, recordsAPattern, errorCorrectAndErase, playedHitsSoundOnce,
                        patternSettings, swingMovesTheOffBeat, programsVolumeAndTuning, copiesAndAppends, buildsSongs, playsInTime, cuesPatterns, playsSongs, followsTheHost, midiClockPlaysIt,
                        memoryHoldsWhatItShould, anyKeysAtAll })
        test();
    std::printf (failures == 0 ? "All Drumtraks engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
