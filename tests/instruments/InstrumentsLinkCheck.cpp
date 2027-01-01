// One program holding every Omega instrument, the way Omega Rack will: the instrument
// libraries linked into a single binary (it would not link if two products shared a global
// symbol), each instrument checked for its identity and driven through the lockstep engine
// interface, never processBlock.
//
// Per instrument:
//   - getName(), the product type id and the preset folder name the product, not the binary;
//   - with HOST SYNC off and the sequencer running, a few seconds of beginBlock / tickEngine /
//     endBlock give sound that is finite and not silent;
//   - the same render twice gives the same samples, so the comparisons below mean something;
//   - two instances of the same instrument ticked side by side each sound exactly like one alone
//     (no state shared between instances, which the rack's "same instrument in several slots" needs);
//   - a value written into an input's external source, sample by sample, changes the sound.
//
// Exit code 0 = all passed, 1 = a check failed.

#include "Plugin/BmxProcessor.h"
#include "Plugin/Rd78Processor.h"
#include "Plugin/Rd6Processor.h"
#include "Plugin/Rd8Processor.h"
#include "Plugin/Rd9Processor.h"
#include "Plugin/Pro1Processor.h"
#include "Plugin/Seq1601Processor.h"
#include "Plugin/Sq1Processor.h"
#include "Plugin/OxiOneProcessor.h"
#include "Plugin/Sq64Processor.h"
#include "Plugin/Bq10Processor.h"
#include "Plugin/Sy1Processor.h"
#include "Plugin/Rs9Processor.h"
#include "Plugin/MonoPolyProcessor.h"
#include "Plugin/Td3Processor.h"
#include "Plugin/Td3MoProcessor.h"
#include "Plugin/Tb303Processor.h"
#include "Plugin/Mc202Processor.h"
#include "Plugin/DrumtraksProcessor.h"
#include "Plugin/Sp12Processor.h"
#include "Plugin/GrindProcessor.h"
#include "Plugin/VolcaSampleProcessor.h"
#include "Plugin/VolcaBeatsProcessor.h"
#include "Plugin/VolcaBassProcessor.h"
#include "Plugin/VolcaNubassProcessor.h"
#include "Plugin/VolcaKeysProcessor.h"
#include "Plugin/VolcaFmProcessor.h"
#include "Plugin/VolcaKickProcessor.h"
#include "Plugin/VolcaDrumProcessor.h"
#include "Plugin/VolcaModularProcessor.h"
#include "Plugin/BoomChickProcessor.h"
#include "Plugin/DfamProcessor.h"
#include "Plugin/LabyrinthProcessor.h"
#include "Plugin/LmDrumProcessor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "Plugin/Mother32Processor.h"
#include "Plugin/Sds3Processor.h"
#include "Plugin/SubharmoniconProcessor.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace
{
int failures = 0;

#define CHECK(cond)                                                                      \
    do                                                                                   \
    {                                                                                    \
        if (! (cond))                                                                    \
        {                                                                                \
            std::printf ("FAIL line %d: %s\n", __LINE__, #cond);                         \
            ++failures;                                                                  \
        }                                                                                \
    } while (false)

// Fixed render settings, so every run is the same.
constexpr double hostRate = 48000.0;
constexpr int blockSize = 512;
constexpr int numBlocks = 282; // about 3 s at 48 kHz
constexpr float silenceThreshold = 1.0e-3f;

// What the test knows about each product: how to make one, who it should say it is, and which
// input to feed from outside.
struct Instrument
{
    std::function<std::unique_ptr<omega::SynthProcessor>()> create;
    std::string name, typeId;
    std::string externalInput; // a pitch input: a steady +2 V there moves the voice two octaves. Empty: it has no inputs
    bool needsNote = false;    // it has no sequencer to play it
    bool silent = false;       // a sequencer with no sound of its own
};

std::unique_ptr<omega::SynthProcessor> prepared (const Instrument& instrument)
{
    auto p = instrument.create();
    p->setCanSyncToHost (false); // no host transport here: the sequencer runs from its own clock
    p->prepareLockstep (hostRate, blockSize);
    p->startSequencer();
    if (instrument.needsNote)
        p->handleMidi (juce::MidiMessage::noteOn (1, 60, 1.0f));
    return p;
}

// One block of engine samples (kEngineOversampling per host sample), appended to out.
void tickBlock (omega::SynthProcessor& p, std::vector<float>& out, int externalInput, float externalVolts)
{
    p.beginBlock (blockSize);
    for (int i = 0; i < blockSize * omega::SynthProcessor::kEngineOversampling; ++i)
    {
        // Written before each tick, as the rack copies a cable's source every engine sample.
        if (externalInput >= 0)
            p.patchBay().writeExternal (externalInput, externalVolts);
        const auto s = p.tickEngine();
        CHECK (p.isStereo() || s.left == s.right); // the rack plays only the left side of a mono instrument
        out.push_back (s.left);
    }
    p.endBlock();
}

// A whole render from a fresh instance; externalInput < 0 leaves every input as the product patches it.
std::vector<float> render (const Instrument& instrument, int externalInput = -1, float externalVolts = 0.0f)
{
    auto p = prepared (instrument);
    if (externalInput >= 0)
        p->patchBay().setExternal (externalInput, true);

    std::vector<float> out;
    out.reserve ((size_t) (numBlocks * blockSize * omega::SynthProcessor::kEngineOversampling));
    for (int b = 0; b < numBlocks; ++b)
        tickBlock (*p, out, externalInput, externalVolts);
    return out;
}

bool allFinite (const std::vector<float>& s)
{
    for (const float v : s)
        if (! std::isfinite (v))
            return false;
    return true;
}

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float v : s)
        m = std::max (m, std::abs (v));
    return m;
}

float maxDifference (const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size())
        return INFINITY;
    float m = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
        m = std::max (m, std::abs (a[i] - b[i]));
    return m;
}

void checkIdentity (const Instrument& instrument)
{
    auto p = instrument.create();
    CHECK (p->getName() == juce::String (instrument.name));
    CHECK (std::string (p->getProductInfo().typeId) == instrument.typeId);

    // Presets stay where the product plugin keeps them: Documents\Omega\Presets\<product name>.
    const auto folder = p->getPresets().folder().getFullPathName();
    const auto expected = juce::File::getSeparatorString() + "Omega" + juce::File::getSeparatorString() + "Presets"
                          + juce::File::getSeparatorString() + juce::String (instrument.name);
    CHECK (folder.endsWith (expected));
    if (! folder.endsWith (expected))
        std::printf ("  preset folder: %s\n", folder.toRawUTF8());
}

// A renamed product finds the presets saved under its former name, once, and leaves the old folder alone.
void checkRename()
{
    static constexpr omega::ProductInfo family { "Omega Foo", "foo" }, other { "Foo", "foo" };
    CHECK (std::string (omega::shortName (family)) == "Foo" && std::string (omega::shortName (other)) == "Foo");

    using Presets = omega::PresetManager;
    const auto root = juce::File::createTempFile ("omega-rename");
    const auto old = root.getChildFile ("Old/mine.omegapreset");
    CHECK (old.create().wasOk() && old.replaceWithText ("a"));

    CHECK (Presets::folderFor (root, "New", "").getFileName() == "New" && ! root.getChildFile ("New").exists());
    const auto renamed = Presets::folderFor (root, "New", "Old").getChildFile ("mine.omegapreset");
    CHECK (renamed.loadFileAsString() == "a" && old.existsAsFile());

    // Deleted under the new name: it does not come back.
    CHECK (renamed.deleteFile());
    CHECK (! Presets::folderFor (root, "New", "Old").getChildFile ("mine.omegapreset").exists());
    CHECK (Presets::folderFor (root, "Newer", "Missing") == root.getChildFile ("Newer"));
    root.deleteRecursively();
}

void checkLockstep (const Instrument& instrument)
{
    const auto plain = render (instrument);
    std::printf ("  %s: peak %.4f over %d engine samples\n", instrument.name.c_str(), (double) peak (plain), (int) plain.size());
    CHECK (allFinite (plain));
    CHECK (instrument.silent ? peak (plain) == 0.0f : peak (plain) > silenceThreshold);

    // Deterministic: a fresh instance renders the same samples.
    CHECK (maxDifference (plain, render (instrument)) == 0.0f);

    // Two instances ticked in turn, sample by sample within each block as the rack does, each
    // sound exactly like the one rendered alone.
    {
        auto a = prepared (instrument);
        auto b = prepared (instrument);
        std::vector<float> outA, outB;
        for (int blk = 0; blk < numBlocks; ++blk)
        {
            a->beginBlock (blockSize);
            b->beginBlock (blockSize);
            for (int i = 0; i < blockSize * omega::SynthProcessor::kEngineOversampling; ++i)
            {
                outA.push_back (a->tickEngine().left);
                outB.push_back (b->tickEngine().left);
            }
            a->endBlock();
            b->endBlock();
        }
        CHECK (maxDifference (plain, outA) == 0.0f);
        CHECK (maxDifference (plain, outB) == 0.0f);
    }

    // An external source on a pitch input, written every engine sample, changes the sound. Not whole volts: that can be the very note already playing.
    if (instrument.externalInput.empty())
        return;
    auto probe = instrument.create();
    const int input = probe->patchBay().findInput (instrument.externalInput);
    CHECK (input >= 0);
    if (input < 0)
        return;
    const auto fed = render (instrument, input, 1.5f);
    const float difference = maxDifference (plain, fed);
    std::printf ("  %s: external %s at +1.5 V, max difference %.4f\n", instrument.name.c_str(),
                 instrument.externalInput.c_str(), (double) difference);
    CHECK (allFinite (fed));
    CHECK (difference > silenceThreshold);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceRuntime; // processors and their parameter trees expect JUCE to be up

    const std::vector<Instrument> instruments {
        { [] { return std::make_unique<omega::dfam::DfamProcessor>(); }, omega::products::dfam.name, "dfam", "vco1Cv" },
        { [] { return std::make_unique<omega::mother32::Mother32Processor>(); }, omega::products::mother32.name, "mother32", "vco1VOct" },
        { [] { return std::make_unique<omega::subharmonicon::SubharmoniconProcessor>(); }, omega::products::subharmonicon.name, "subharmonicon", "vco1" },
        { [] { return std::make_unique<omega::labyrinth::LabyrinthProcessor>(); }, omega::products::labyrinth.name, "labyrinth", "vco1VOct" },
        { [] { return std::make_unique<omega::sds3::Sds3Processor>(); }, omega::products::sds3.name, "sds3", "pitchPedal", true },
        { [] { return std::make_unique<omega::minipops7::MiniPopsProcessor>(); }, omega::products::minipops7.name, "minipops7", "sync" }, // held high, it stops the steps
        { [] { return std::make_unique<omega::lmdrum::LmDrumProcessor>(); }, omega::products::lmdrum.name, "lmdrum", "sync" },
        { [] { return std::make_unique<omega::bmx::BmxProcessor>(); }, omega::products::bmx.name, "bmx", "" },
        { [] { return std::make_unique<omega::rd78::Rd78Processor>(); }, omega::products::rd78.name, "rd78", "sync" },
        { [] { return std::make_unique<omega::rd6::Rd6Processor>(); }, omega::products::rd6.name, "rd6", "sync" },
        { [] { return std::make_unique<omega::rd8::Rd8Processor>(); }, omega::products::rd8.name, "rd8", "" },
        { [] { return std::make_unique<omega::rd9::Rd9Processor>(); }, omega::products::rd9.name, "rd9", "" },
        { [] { return std::make_unique<omega::pro1::Pro1Processor>(); }, omega::products::pro1.name, "pro1", "cutoffCv", true },
        { [] { return std::make_unique<omega::seq1601::Seq1601Processor>(); }, omega::products::seq1601.name, "seq1601", "", false, true },
        { [] { return std::make_unique<omega::bq10::Bq10Processor>(); }, omega::products::bq10.name, "bq10", "", false, true },
        { [] { return std::make_unique<omega::sy1::Sy1Processor>(); }, omega::products::sy1.name, "sy1", "tune1", true },
        { [] { return std::make_unique<omega::rs9::Rs9Processor>(); }, omega::products::rs9.name, "rs9", "", false, true },
        { [] { return std::make_unique<omega::monopoly::MonoPolyProcessor>(); }, omega::products::monopoly.name, "monopoly", "cvIn", true, false },
        { [] { return std::make_unique<omega::td3::Td3Processor>(); }, omega::products::td3.name, "td3", "", false, false },
        { [] { return std::make_unique<omega::td3mo::Td3MoProcessor>(); }, omega::products::td3mo.name, "td3mo", "cvIn", false, false },
        { [] { return std::make_unique<omega::tb303::Tb303Processor>(); }, omega::products::tb303.name, "tb303", "sync", false, false },
        { [] { return std::make_unique<omega::mc202::Mc202Processor>(); }, omega::products::mc202.name, "mc202", "syncIn", false, false },
        { [] { return std::make_unique<omega::drumtraks::DrumtraksProcessor>(); }, omega::products::drumtraks.name, "drumtraks", "" },
        { [] { return std::make_unique<omega::sp12::Sp12Processor>(); }, omega::products::sp12.name, "sp12", "" },
        { [] { return std::make_unique<omega::grind::GrindProcessor>(); }, omega::products::grind.name, "grind", "vOct", false, false },
        { [] { return std::make_unique<omega::volcasample::VolcaSampleProcessor>(); }, omega::products::volcasample.name, "volcasample", "sync" },
        { [] { return std::make_unique<omega::volcabeats::VolcaBeatsProcessor>(); }, omega::products::volcabeats.name, "volcabeats", "sync" },
        { [] { return std::make_unique<omega::volcabass::VolcaBassProcessor>(); }, omega::products::volcabass.name, "volcabass", "sync" },
        { [] { return std::make_unique<omega::volcanubass::VolcaNubassProcessor>(); }, omega::products::volcanubass.name, "volcanubass", "sync" },
        { [] { return std::make_unique<omega::volcakeys::VolcaKeysProcessor>(); }, omega::products::volcakeys.name, "volcakeys", "sync" },
        { [] { return std::make_unique<omega::volcafm::VolcaFmProcessor>(); }, omega::products::volcafm.name, "volcafm", "sync" },
        { [] { return std::make_unique<omega::volcakick::VolcaKickProcessor>(); }, omega::products::volcakick.name, "volcakick", "sync" },
        { [] { return std::make_unique<omega::volcadrum::VolcaDrumProcessor>(); }, omega::products::volcadrum.name, "volcadrum", "sync" },
        { [] { return std::make_unique<omega::volcamodular::VolcaModularProcessor>(); }, omega::products::volcamodular.name, "volcamodular", "sync" },
        { [] { return std::make_unique<omega::boomchick::BoomChickProcessor>(); }, omega::products::boomchick.name, "boomchick", "clock" },
        { [] { return std::make_unique<omega::sq1::Sq1Processor>(); }, omega::products::sq1.name, "sq1", "", false, true },
        { [] { return std::make_unique<omega::oxione::OxiOneProcessor>(); }, omega::products::oxione.name, "oxione", "", false, true },
        { [] { return std::make_unique<omega::sq64::Sq64Processor>(); }, omega::products::sq64.name, "sq64", "", false, true },
    };

    // A saved rack names its instruments by type id, so no two may share one.
    std::set<std::string> typeIds;
    for (const auto& instrument : instruments)
        typeIds.insert (instrument.typeId);
    CHECK (typeIds.size() == instruments.size());

    checkRename();

    for (const auto& instrument : instruments)
    {
        std::printf ("%s\n", instrument.name.c_str());
        checkIdentity (instrument);
        checkLockstep (instrument);
    }

    std::printf (failures == 0 ? "All instrument link checks passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
