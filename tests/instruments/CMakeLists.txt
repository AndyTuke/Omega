# omega-instruments-link-check: every instrument library linked into one program, as Omega Rack
# links them. It lives in tests/ because it names the products; omega-core never depends on one.
# Building it proves the libraries link together without duplicate symbols; running it checks
# each instrument's identity and drives it through the lockstep engine interface (run with ctest).
juce_add_console_app(omega-instruments-link-check PRODUCT_NAME "omega-instruments-link-check")
target_sources(omega-instruments-link-check PRIVATE InstrumentsLinkCheck.cpp)
target_link_libraries(omega-instruments-link-check PRIVATE
    omega-dfam-instrument
    omega-mother32-instrument
    omega-subharmonicon-instrument
    omega-labyrinth-instrument
    omega-sds3-instrument
    omega-minipops7-instrument
    omega-lmdrum-instrument
    omega-bmx-instrument
    omega-rd78-instrument
    omega-rd6-instrument
    omega-rd8-instrument
    omega-rd9-instrument
    omega-pro1-instrument
    omega-seq1601-instrument
    omega-bq10-instrument
    omega-sy1-instrument
    omega-rs9-instrument
    omega-monopoly-instrument
    omega-td3-instrument
    omega-td3mo-instrument
    omega-tb303-instrument
    omega-grind-instrument
    omega-volcasample-instrument
    omega-volcabeats-instrument
    omega-volcabass-instrument
    omega-volcanubass-instrument
    omega-volcakeys-instrument
    omega-volcafm-instrument
    omega-volcakick-instrument
    omega-volcadrum-instrument
    omega-volcamodular-instrument
    omega-boomchick-instrument
    omega-sq1-instrument
    omega-oxione-instrument
    omega-sq64-instrument
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
# The same JUCE switches omega_add_plugin gives every plugin.
target_compile_definitions(omega-instruments-link-check PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
add_test(NAME omega-instruments-link-check COMMAND omega-instruments-link-check)
set_tests_properties(omega-instruments-link-check PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
