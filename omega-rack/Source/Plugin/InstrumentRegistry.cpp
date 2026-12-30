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
#include "Plugin/Ab16Processor.h"
#include "Plugin/Qg8Processor.h"
#include "Plugin/Sy1Processor.h"
#include "Plugin/Rs9Processor.h"
#include "Plugin/MonoPolyProcessor.h"
#include "Plugin/Td3Processor.h"
#include "Plugin/Td3MoProcessor.h"
#include "Plugin/GrindProcessor.h"
#include "Plugin/VSampleProcessor.h"
#include "Plugin/VBeatsProcessor.h"
#include "Plugin/VTrioProcessor.h"
#include "Plugin/VTubeProcessor.h"
#include "Plugin/VKeysProcessor.h"
#include "Plugin/VFmProcessor.h"
#include "Plugin/VThumpProcessor.h"
#include "Plugin/VPercProcessor.h"
#include "Plugin/VModularProcessor.h"
#include "Plugin/Bc5Processor.h"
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
        { InstrumentType::synths, &grind::GrindProcessor::product,                 [] { return std::make_unique<grind::GrindProcessor>(); } },
        { InstrumentType::drums, &vsample::VSampleProcessor::product,             [] { return std::make_unique<vsample::VSampleProcessor>(); } },
        { InstrumentType::drums, &vbeats::VBeatsProcessor::product,               [] { return std::make_unique<vbeats::VBeatsProcessor>(); } },
        { InstrumentType::synths, &vtrio::VTrioProcessor::product,                [] { return std::make_unique<vtrio::VTrioProcessor>(); } },
        { InstrumentType::synths, &vtube::VTubeProcessor::product,                [] { return std::make_unique<vtube::VTubeProcessor>(); } },
        { InstrumentType::synths, &vkeys::VKeysProcessor::product,                [] { return std::make_unique<vkeys::VKeysProcessor>(); } },
        { InstrumentType::synths, &vfm::VFmProcessor::product,                    [] { return std::make_unique<vfm::VFmProcessor>(); } },
        { InstrumentType::drums, &vthump::VThumpProcessor::product,               [] { return std::make_unique<vthump::VThumpProcessor>(); } },
        { InstrumentType::drums, &vperc::VPercProcessor::product,                 [] { return std::make_unique<vperc::VPercProcessor>(); } },
        { InstrumentType::synths, &vmodular::VModularProcessor::product,          [] { return std::make_unique<vmodular::VModularProcessor>(); } },
        { InstrumentType::drums, &bc5::Bc5Processor::product,                     [] { return std::make_unique<bc5::Bc5Processor>(); } },
        { InstrumentType::sequencers, &ab16::Ab16Processor::product,                   [] { return std::make_unique<ab16::Ab16Processor>(); } },
        { InstrumentType::sequencers, &qg8::Qg8Processor::product,                    [] { return std::make_unique<qg8::Qg8Processor>(); } },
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
