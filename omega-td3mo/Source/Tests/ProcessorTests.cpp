// Unit tests for the TD-3-MO driven as a host drives it. Run by CTest.

#include "Plugin/Td3MoFactoryPresets.h"
#include "Plugin/Td3MoProcessor.h"

#include <Tests/NoDialogs.h>
#include <Tests/BassLineProcessorTests.h>

int main() { return omega::bassline::tests::runAll<omega::td3mo::Td3MoProcessor> ("TD-3-MO", omega::td3mo::factoryPresets()); }
