#include "Plugin/BoomChickBeats.h"

#include <functional>
#include <map>

namespace omega::boomchick
{
namespace
{
// A beat being written into one save after another, each starting as a copy of the one before.
class Beat
{
public:
    explicit Beat (Tracks& t) : tracks (t) {}

    // A row of steps: x a hit, 2 to 8 a roll, ? half the time, q now and then, < early, > late, a and b on the first and the second
    // time round of every two, d on the last of every four. The track is as long as its row; spaces are for the eye.
    Beat& row (int track, const char* steps, int division = 1, int swing = 0, int human = 0)
    {
        tracks.clearSteps (now, track);
        int i = 0;
        for (const char* c = steps; *c != 0 && i < Tracks::maxSteps; ++c)
        {
            if (*c == ' ')
                continue;
            TrackStep s { *c != '.' };
            if (*c >= '2' && *c <= '8') s.rolls = *c - '0';
            if (*c == '?') s.chance = 10;
            if (*c == 'q') s.chance = 15;
            if (*c == '<') s.shift = -0.16f;
            if (*c == '>') s.shift = 0.16f;
            if (*c == 'a') s.chance = TrackChance::codeFor (0, 2);
            if (*c == 'b') s.chance = TrackChance::codeFor (1, 2);
            if (*c == 'd') s.chance = TrackChance::codeFor (3, 4);
            tracks.setStep (now, track, i++, s);
        }
        tracks.setSetting (now, track, trackLength, i);
        tracks.setSetting (now, track, trackDivision, division);
        tracks.setSetting (now, track, trackSwing, swing);
        tracks.setSetting (now, track, trackHuman, human);
        return *this;
    }
    Beat& next()
    {
        tracks.copy (now, now + 1);
        ++now;
        return *this;
    }

private:
    Tracks& tracks;
    int now = 0;
};

enum { K = kickTrack, S = snareTrack, D1 = drum1Track, D2 = drum2Track, CH = closedTrack, OH = openTrack };

const std::map<std::string_view, std::function<void (Beat&)>>& beats()
{
    static const std::map<std::string_view, std::function<void (Beat&)>> all {
        { "Init", [] (Beat& b) {
            b.row (K, "x... x... x... x...").row (S, ".... x... .... x...").row (CH, "x.x. x.x. x.x. x.x.").row (D1, ".... .... .... ....").row (D2, ".... .... .... ....").row (OH, ".... .... .... ....");
            b.next().row (S, ".... x... .... x..2").row (OH, ".... .... .... ..x."); } },
        { "Thunder And Tweet", [] (Beat& b) {
            b.row (K, "x... ..x. ..x. ...?").row (S, ".... x... .... x...").row (D1, "...x .... .x.. ..>.").row (D2, "..x. ...x ..x. .b..").row (CH, "x.x. x.x2 x.x. x.xx", 1, 3).row (OH, ".... .... .... ..x.");
            b.next().row (K, "x..x ..x. ..x. ..x.").row (D2, "..x. ..x. x..x .3.."); } },
        { "Five Against", [] (Beat& b) {
            b.row (K, "x... x... x... x...").row (S, ".... x... .... x..?").row (D1, "x..x.").row (D2, "..x...x").row (CH, "xx.").row (OH, "..x. ..x. ..x. ..a.");
            b.next().row (D1, "x.x..").row (D2, "x...x.."); } },
        { "Low Ceiling", [] (Beat& b) {
            b.row (K, "x... .... ..x. ....").row (S, ".... .... x... ....").row (D1, "x.....x....?....").row (D2, "....q...").row (CH, "x.3. x.x. x.4. x.x2").row (OH, ".... ..x. .... ....");
            b.next().row (K, "x..x .... ..x. .x..").row (CH, "x.3. x.6. x.4. 8.x."); } },
        { "Rubber Floor", [] (Beat& b) {
            b.row (K, "x... x... x... x..q").row (S, ".... x... .... x...").row (D1, "..x. ..x. ..xx ..x.").row (D2, "...x .... ...x .?..").row (CH, "xxxx xxxx xxxx xxxx", 1, 4, 2).row (OH, "..x. ..x. ..x. ..x.");
            b.next().row (D1, "..xx ..x. .x.x ..x.").row (K, "x... x... x... x.x."); } },
        { "Marching Ants", [] (Beat& b) {
            b.row (K, "x... .... x... ....").row (S, "x.xx x.x3 x.xx x4.x", 1, 0, 3).row (D1, "x... x...").row (D2, "..x. ..x. ..x. .xx.").row (CH, "..x.").row (OH, ".... .... .... ....");
            b.next().row (S, "x3xx x.x3 x5.x 6.4."); } },
        { "Tin Opera", [] (Beat& b) {
            b.row (K, "x..x ..x. ...x ..x.").row (S, ".... x... .... x...").row (D1, "x... ..x.").row (D2, "x.x. .x.x ..x. x.x?").row (CH, "...x").row (OH, ".... .... ..x. ....");
            b.next().row (D2, "xx.x .2.x .x3. x.x."); } },
        { "Slow Reptile", [] (Beat& b) {
            b.row (K, "x..> .... .x.. ..x.", 1, 5).row (S, ".... >... .... >...").row (D1, "x... .... ..>. ....").row (D2, ".... ...? .... .>..").row (CH, "x.x. x.xx x.x. xxx.", 1, 7, 2).row (OH, ".... .... .... ..x.", 1, 7);
            b.next().row (K, "x..> ..x. .x.. x.x.", 1, 5); } },
        { "Pocket Jungle", [] (Beat& b) {
            b.row (K, "x.x. .... ..xx ....").row (S, ".... x..x .x.. x..?").row (D1, "x... .... ..x. ....").row (D2, ".... ..x. .... ..q.").row (CH, "x.xx x.xx x.x3 x.xx").row (OH, ".... .... .... ..x.");
            b.next().row (K, "x.x. ...x ..x. ....").row (S, ".... x..x .x.3 .x.x"); } },
        { "Orbiting", [] (Beat& b) {
            b.row (K, "x... x... x...").row (S, "...x ....", 2).row (D1, "x..", 3).row (D2, "x.x..", 2).row (CH, "x.x.x.x").row (OH, "..x", 4);
            b.next().row (D2, "x..x.", 2).row (D1, "xx.", 3); } },
        { "Bent Toms", [] (Beat& b) {
            b.row (K, "x... .... x... ....").row (S, ".... x... .... x...").row (D1, "..x. .x.. x..x ..2.").row (D2, "x..x ..x. .x.. x.x.").row (CH, "x.x. x.x. x.x. x.x.", 1, 0, 4).row (OH, ".... .... .... ...a");
            b.next().row (D1, "3.x. .x.. x..x ..4.").row (D2, "x..x ..x. .x3. x.x."); } },
        { "Broken Lift", [] (Beat& b) {
            b.row (K, "x... ...x ..x. ....").row (S, ".... x... .... x.<.").row (D1, ".... ..x. ...x ....").row (D2, "x... .... .... ....", 1).row (CH, "xx.x xx.x xx.x x5.x").row (OH, "...x .... .... ....");
            b.next().row (K, "x... ...x .xx. ...x").row (S, ".... x... .x.. x.<."); } },
        { "Siren Street", [] (Beat& b) {
            b.row (K, "x... x... x... x...").row (S, ".... x... .... x...").row (D1, "x... .... .... ....", 2).row (D2, "..x. x..x ..x. x..x").row (CH, "..x. ..x. ..x. ..xx").row (OH, ".... .... .... ..x.");
            b.next().row (D2, "..x. x.4x ..x. x..8"); } },
        { "Woodpecker", [] (Beat& b) {
            b.row (K, "x... ..x. x... ....").row (S, ".... .... x... ....").row (D1, "x.4. ..x. 6... x.x.").row (D2, ".x.x x.8. .x.x x...").row (CH, "x... x.x. x... x.x.").row (OH, ".... .... .... ..d.");
            b.next().row (D1, "x.4. 8.x. 6... x.5.").row (D2, ".x.x x... .7.x x..."); } },
        { "Deep Diver", [] (Beat& b) {
            b.row (K, "x... .... .... ....").row (S, ".... .... .... x...").row (D1, "x.....x...").row (D2, "...?..").row (CH, "x..x..x. x..x..x.").row (OH, ".... .... ..x. .... .... .... .... ....");
            b.next().row (K, "x... .... ..x. ....").row (D1, "x...x....."); } },
        { "Fast Train", [] (Beat& b) {
            b.row (K, "x... x... x... x...").row (S, ".x.x .x.x .x.x .x.2", 1, 0, 2).row (D1, "x..x..x.").row (D2, ".... x... .... x.x.").row (CH, "..x. ..x. ..x. ..x.").row (OH, ".... .... .... ..b.");
            b.next().row (S, "xx.x .x.x xx.x 3x.4", 1, 0, 2); } },
        { "Glass Marbles", [] (Beat& b) {
            b.row (K, "x... ...? ..x. ....").row (S, ".... x... .... x...").row (D1, "x..x..x..x..").row (D2, "?x.?x.x?x.").row (CH, "x.x. ..x. x.x. ..x.", 1, 4).row (OH, ".... ...x .... ....", 1, 4);
            b.next().row (D1, "x..x..2..x..").row (D2, "?x.?x3x?x."); } },
    };
    return all;
}
} // namespace

void playBeat (std::string_view preset, BoomChickMemory& memory, Tracks& tracks)
{
    memory.clear();
    for (int s = 0; s < Tracks::numSlots; ++s)
        tracks.clear (s);
    const auto found = beats().find (preset);
    if (found == beats().end())
        return;
    Beat beat (tracks);
    found->second (beat);
    tracks.copy (0, Tracks::working);
    constexpr int order[] = { 0, 0, 0, 1 };
    for (int i = 0; i < 4; ++i)
        memory.setPart (0, i, order[i]);
}
} // namespace omega::boomchick
