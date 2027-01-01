#include "Plugin/InstrumentRegistry.h"

#include "Plugin/BmxProcessor.h"
#include "Plugin/DfamProcessor.h"
#include "Plugin/LabyrinthProcessor.h"
#include "Plugin/LmDrumProcessor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "Plugin/Mother32Processor.h"
#include "Plugin/Rd78Processor.h"
#include "Plugin/Rd6Processor.h"
#include "Plugin/Rd8Processor.h"
#include "Plugin/Pro1Processor.h"
#include "Plugin/Rd9Processor.h"
#include "Plugin/Seq1601Processor.h"
#include "Plugin/Bq10Processor.h"
#include "Plugin/Sq1Processor.h"
#include "Plugin/OxiOneProcessor.h"
#include "Plugin/Sq64Processor.h"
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
#include "Plugin/Sds3Processor.h"
#include "Plugin/SubharmoniconProcessor.h"

namespace omega::rack
{
const std::vector<InstrumentType>& instrumentTypes()
{
    static const std::vector<InstrumentType> types {
        { InstrumentType::drums, &dfam::DfamProcessor::product,                   [] { return std::make_unique<dfam::DfamProcessor>(); } },
        { InstrumentType::synths, &mother32::Mother32Processor::product,           [] { return std::make_unique<mother32::Mother32Processor>(); } },
        { InstrumentType::synths, &subharmonicon::SubharmoniconProcessor::product, [] { return std::make_unique<subharmonicon::SubharmoniconProcessor>(); } },
        { InstrumentType::synths, &labyrinth::LabyrinthProcessor::product,         [] { return std::make_unique<labyrinth::LabyrinthProcessor>(); } },
        { InstrumentType::drums, &sds3::Sds3Processor::product,                   [] { return std::make_unique<sds3::Sds3Processor>(); } },
        { InstrumentType::drums, &minipops7::MiniPopsProcessor::product,           [] { return std::make_unique<minipops7::MiniPopsProcessor>(); } },
        { InstrumentType::drums, &lmdrum::LmDrumProcessor::product,               [] { return std::make_unique<lmdrum::LmDrumProcessor>(); } },
        { InstrumentType::drums, &bmx::BmxProcessor::product,                     [] { return std::make_unique<bmx::BmxProcessor>(); } },
        { InstrumentType::drums, &rd78::Rd78Processor::product,                   [] { return std::make_unique<rd78::Rd78Processor>(); } },
        { InstrumentType::drums, &drumtraks::DrumtraksProcessor::product,         [] { return std::make_unique<drumtraks::DrumtraksProcessor>(); } },
        { InstrumentType::drums, &sp12::Sp12Processor::product,                   [] { return std::make_unique<sp12::Sp12Processor>(); } },
        { InstrumentType::drums, &rd6::Rd6Processor::product,                     [] { return std::make_unique<rd6::Rd6Processor>(); } },
        { InstrumentType::drums, &rd8::Rd8Processor::product,                     [] { return std::make_unique<rd8::Rd8Processor>(); } },
        { InstrumentType::drums, &rd9::Rd9Processor::product,                     [] { return std::make_unique<rd9::Rd9Processor>(); } },
        { InstrumentType::synths, &pro1::Pro1Processor::product,                   [] { return std::make_unique<pro1::Pro1Processor>(); } },
        { InstrumentType::sequencers, &seq1601::Seq1601Processor::product,             [] { return std::make_unique<seq1601::Seq1601Processor>(); } },
        { InstrumentType::sequencers, &bq10::Bq10Processor::product,                   [] { return std::make_unique<bq10::Bq10Processor>(); } },
        { InstrumentType::synths, &sy1::Sy1Processor::product,                     [] { return std::make_unique<sy1::Sy1Processor>(); } },
        { InstrumentType::sequencers, &rs9::Rs9Processor::product,                     [] { return std::make_unique<rs9::Rs9Processor>(); } },
        { InstrumentType::synths, &monopoly::MonoPolyProcessor::product,           [] { return std::make_unique<monopoly::MonoPolyProcessor>(); } },
        { InstrumentType::synths, &td3::Td3Processor::product,                     [] { return std::make_unique<td3::Td3Processor>(); } },
        { InstrumentType::synths, &td3mo::Td3MoProcessor::product,                 [] { return std::make_unique<td3mo::Td3MoProcessor>(); } },
        { InstrumentType::synths, &tb303::Tb303Processor::product,                [] { return std::make_unique<tb303::Tb303Processor>(); } },
        { InstrumentType::synths, &mc202::Mc202Processor::product,                [] { return std::make_unique<mc202::Mc202Processor>(); } },
        { InstrumentType::synths, &grind::GrindProcessor::product,                 [] { return std::make_unique<grind::GrindProcessor>(); } },
        { InstrumentType::drums, &volcasample::VolcaSampleProcessor::product,             [] { return std::make_unique<volcasample::VolcaSampleProcessor>(); } },
        { InstrumentType::drums, &volcabeats::VolcaBeatsProcessor::product,               [] { return std::make_unique<volcabeats::VolcaBeatsProcessor>(); } },
        { InstrumentType::synths, &volcabass::VolcaBassProcessor::product,                [] { return std::make_unique<volcabass::VolcaBassProcessor>(); } },
        { InstrumentType::synths, &volcanubass::VolcaNubassProcessor::product,                [] { return std::make_unique<volcanubass::VolcaNubassProcessor>(); } },
        { InstrumentType::synths, &volcakeys::VolcaKeysProcessor::product,                [] { return std::make_unique<volcakeys::VolcaKeysProcessor>(); } },
        { InstrumentType::synths, &volcafm::VolcaFmProcessor::product,                    [] { return std::make_unique<volcafm::VolcaFmProcessor>(); } },
        { InstrumentType::drums, &volcakick::VolcaKickProcessor::product,               [] { return std::make_unique<volcakick::VolcaKickProcessor>(); } },
        { InstrumentType::drums, &volcadrum::VolcaDrumProcessor::product,                 [] { return std::make_unique<volcadrum::VolcaDrumProcessor>(); } },
        { InstrumentType::synths, &volcamodular::VolcaModularProcessor::product,          [] { return std::make_unique<volcamodular::VolcaModularProcessor>(); } },
        { InstrumentType::drums, &boomchick::BoomChickProcessor::product,                     [] { return std::make_unique<boomchick::BoomChickProcessor>(); } },
        { InstrumentType::sequencers, &sq1::Sq1Processor::product,                   [] { return std::make_unique<sq1::Sq1Processor>(); } },
        { InstrumentType::sequencers, &oxione::OxiOneProcessor::product,                    [] { return std::make_unique<oxione::OxiOneProcessor>(); } },
        { InstrumentType::sequencers, &sq64::Sq64Processor::product,                 [] { return std::make_unique<sq64::Sq64Processor>(); } },
    };
    return types;
}

const InstrumentType* findInstrument (const juce::String& typeId)
{
    for (const auto& type : instrumentTypes())
        if (typeId == type.info->typeId)
            return &type;
    return nullptr;
}
} // namespace omega::rack
