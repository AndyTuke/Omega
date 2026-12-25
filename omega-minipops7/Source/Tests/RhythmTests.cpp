// Unit tests for the Mini Pops 7's 20 rhythms. Plain executable, run by CTest.

#include "Sequencer/MiniPopsRhythms.h"

#include <Tests/TestSupport.h>

#include <memory>
#include <set>
#include <string>

namespace
{
int failures = 0;

using namespace omega::minipops7;

const omega::DrumPattern& find (const std::string& name)
{
    for (const auto& r : rhythms)
        if (name == r.name)
            return r.pattern;
    CHECK (! "a rhythm of this name");
    return rhythms[0].pattern;
}

void everyRhythmIsTwoWholeBars()
{
    std::set<std::string> names;
    for (const auto& r : rhythms)
    {
        CHECK (names.insert (r.name).second);
        const auto& p = r.pattern;
        CHECK (p.length % p.stepsPerQuarter == 0);
        const int quarters = p.length / p.stepsPerQuarter;
        CHECK (quarters == 8 || (quarters == 6 && std::string (r.name).find ("Waltz") != std::string::npos));
        std::uint64_t all = 0;
        for (const auto row : p.hits)
            all |= row;
        CHECK ((all & 1) != 0);               // something on beat 1
        CHECK ((all >> p.length) == 0);       // nothing past the end
        CHECK (p.hits[bassDrum] != 0);
    }
}

void theTextbookOnesReadRight()
{
    using omega::drumRow;
    CHECK (find ("Bossa Nova").hits[cowbell] == drumRow ("x..x..x...x..x.."));  // 1 4 7 11 14
    CHECK (find ("Rock 1").hits[snare1] == drumRow ("..x...x...x...x."));       // beats 2 and 4
    CHECK (find ("Tango").hits[bassDrum] == drumRow ("x.x.x.x.x.x.x.x."));
    CHECK (find ("March 2/4").stepsPerQuarter == 3);
}

void playedBySharedSequencer()
{
    auto s = std::make_unique<omega::DrumSequencer>();
    for (int i = 0; i < (int) rhythms.size(); ++i)
    {
        const auto& p = rhythms[(std::size_t) i].pattern;
        s->setPattern (i, p);
        CHECK (s->pattern (i) == p);
        s->selectPattern (i);
        s->rewind();
        for (int step = 0; step < p.length * 2; ++step)
        {
            const auto h = s->pulse();
            for (int v = 0; v < numVoices; ++v)
                CHECK (h.has (v) == ((p.hits[(std::size_t) v] >> (step % p.length) & 1) != 0));
        }
    }
}
} // namespace

int main()
{
    static_assert (numVoices <= omega::DrumPattern::maxVoices && rhythms.size() <= omega::DrumSequencer::numPatterns);
    everyRhythmIsTwoWholeBars();
    theTextbookOnesReadRight();
    playedBySharedSequencer();

    std::printf (failures == 0 ? "All Mini Pops 7 rhythm tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
