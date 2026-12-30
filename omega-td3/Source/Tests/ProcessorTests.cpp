// Unit tests for the TD-3 driven as a host drives it. Run by CTest.

#include "Plugin/Td3FactoryPresets.h"
#include "Plugin/Td3Processor.h"

#include <Tests/NoDialogs.h>
#include <Tests/BassLineProcessorTests.h>

int main() { return omega::bassline::tests::runAll<omega::td3::Td3Processor> ("TD-3", omega::td3::factoryPresets()); }
