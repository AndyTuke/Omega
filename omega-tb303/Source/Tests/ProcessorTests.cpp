// Unit tests for the TB-303 driven as a host drives it. Run by CTest.

#include "Plugin/Tb303FactoryPresets.h"
#include "Plugin/Tb303Processor.h"

#include <Tests/NoDialogs.h>
#include <Tests/BassLineProcessorTests.h>

int main() { return omega::bassline::tests::runAll<omega::tb303::Tb303Processor> ("TB-303", omega::tb303::factoryPresets()); }
