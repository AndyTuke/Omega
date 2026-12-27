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
#include "Plugin/Sy1Processor.h"
#include "Plugin/Rs9Processor.h"
#include "Plugin/MonoPolyProcessor.h"
#include "Plugin/Td3Processor.h"
#include "Plugin/Td3MoProcessor.h"
#include "Plugin/Sds3Processor.h"
#include "Plugin/SubharmoniconProcessor.h"

namespace omega::rack
{
const std::vector<InstrumentType>& instrumentTypes()
{
    static const std::vector<InstrumentType> types {
        { &dfam::DfamProcessor::product,                   [] { return std::make_unique<dfam::DfamProcessor>(); } },
        { &mother32::Mother32Processor::product,           [] { return std::make_unique<mother32::Mother32Processor>(); } },
        { &subharmonicon::SubharmoniconProcessor::product, [] { return std::make_unique<subharmonicon::SubharmoniconProcessor>(); } },
        { &labyrinth::LabyrinthProcessor::product,         [] { return std::make_unique<labyrinth::LabyrinthProcessor>(); } },
        { &sds3::Sds3Processor::product,                   [] { return std::make_unique<sds3::Sds3Processor>(); } },
        { &minipops7::MiniPopsProcessor::product,           [] { return std::make_unique<minipops7::MiniPopsProcessor>(); } },
        { &lmdrum::LmDrumProcessor::product,               [] { return std::make_unique<lmdrum::LmDrumProcessor>(); } },
        { &bmx::BmxProcessor::product,                     [] { return std::make_unique<bmx::BmxProcessor>(); } },
        { &rd78::Rd78Processor::product,                   [] { return std::make_unique<rd78::Rd78Processor>(); } },
        { &rd6::Rd6Processor::product,                     [] { return std::make_unique<rd6::Rd6Processor>(); } },
        { &rd8::Rd8Processor::product,                     [] { return std::make_unique<rd8::Rd8Processor>(); } },
        { &rd9::Rd9Processor::product,                     [] { return std::make_unique<rd9::Rd9Processor>(); } },
        { &pro1::Pro1Processor::product,                   [] { return std::make_unique<pro1::Pro1Processor>(); } },
        { &seq1601::Seq1601Processor::product,             [] { return std::make_unique<seq1601::Seq1601Processor>(); } },
        { &bq10::Bq10Processor::product,                   [] { return std::make_unique<bq10::Bq10Processor>(); } },
        { &sy1::Sy1Processor::product,                     [] { return std::make_unique<sy1::Sy1Processor>(); } },
        { &rs9::Rs9Processor::product,                     [] { return std::make_unique<rs9::Rs9Processor>(); } },
        { &monopoly::MonoPolyProcessor::product,           [] { return std::make_unique<monopoly::MonoPolyProcessor>(); } },
        { &td3::Td3Processor::product,                     [] { return std::make_unique<td3::Td3Processor>(); } },
        { &td3mo::Td3MoProcessor::product,                 [] { return std::make_unique<td3mo::Td3MoProcessor>(); } },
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
