# Omega Rack: Omega instruments and sequencers patched together, with a mixer. Not an instrument
# itself: it links the -instrument libraries (docs/rack/design.md).
omega_add_plugin(omega-rack
    PLUGIN_CODE Orck
    CLAP_ID "com.transwarp.omega-rack"   CLAP_FEATURES instrument synthesizer stereo
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE)

target_link_libraries(omega-rack PRIVATE
    omega-effects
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
    omega-mc202-instrument
    omega-drumtraks-instrument
    omega-sp12-instrument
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
    omega-sq64-instrument)

# Unit tests for the rack engine: the rack driven offline through processBlock, as a host would,
# with real instruments in its slots (run with ctest). Linked to the plugin's shared code like the
# preview programs; the instruments' Source/ folders are on the include path for their public views.
juce_add_console_app(omega-rack-tests PRODUCT_NAME "omega-rack-tests")
target_sources(omega-rack-tests PRIVATE Source/Tests/RackTests.cpp)
target_include_directories(omega-rack-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core"
    "${CMAKE_SOURCE_DIR}/omega-dfam/Source"
    "${CMAKE_SOURCE_DIR}/omega-mother32/Source"
    "${CMAKE_SOURCE_DIR}/omega-subharmonicon/Source"
    "${CMAKE_SOURCE_DIR}/omega-labyrinth/Source"
    "${CMAKE_SOURCE_DIR}/omega-minipops7/Source"
    "${CMAKE_SOURCE_DIR}/omega-lmdrum/Source"
    "${CMAKE_SOURCE_DIR}/omega-bmx/Source"
    "${CMAKE_SOURCE_DIR}/omega-rd78/Source"
    "${CMAKE_SOURCE_DIR}/omega-rd6/Source"
    "${CMAKE_SOURCE_DIR}/omega-rd8/Source"
    "${CMAKE_SOURCE_DIR}/omega-rd9/Source"
    "${CMAKE_SOURCE_DIR}/omega-pro1/Source"
    "${CMAKE_SOURCE_DIR}/omega-seq1601/Source"
    "${CMAKE_SOURCE_DIR}/omega-bq10/Source"
    "${CMAKE_SOURCE_DIR}/omega-sy1/Source"
    "${CMAKE_SOURCE_DIR}/omega-rs9/Source"
    "${CMAKE_SOURCE_DIR}/omega-monopoly/Source"
    "${CMAKE_SOURCE_DIR}/omega-td3/Source"
    "${CMAKE_SOURCE_DIR}/omega-td3mo/Source"
    "${CMAKE_SOURCE_DIR}/omega-tb303/Source"
    "${CMAKE_SOURCE_DIR}/omega-mc202/Source"
    "${CMAKE_SOURCE_DIR}/omega-drumtraks/Source"
    "${CMAKE_SOURCE_DIR}/omega-sp12/Source"
    "${CMAKE_SOURCE_DIR}/omega-grind/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcasample/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcabeats/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcabass/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcanubass/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcakeys/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcafm/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcakick/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcadrum/Source"
    "${CMAKE_SOURCE_DIR}/omega-volcamodular/Source"
    "${CMAKE_SOURCE_DIR}/omega-boomchick/Source"
    "${CMAKE_SOURCE_DIR}/omega-sq1/Source"
    "${CMAKE_SOURCE_DIR}/omega-oxione/Source"
    "${CMAKE_SOURCE_DIR}/omega-sq64/Source")
target_link_libraries(omega-rack-tests PRIVATE omega-rack omega-core)
foreach(part 1 2 3 4 5 6) # side by side: the slowest tests in Omega
    add_test(NAME omega-rack-tests-${part} COMMAND omega-rack-tests part ${part} 6)
    set_tests_properties(omega-rack-tests-${part} PROPERTIES TIMEOUT 600) # a Debug assertion dialog must not hang ctest
endforeach()
foreach(type dfam mother32 subharmonicon labyrinth sds3 minipops7 bmx lmdrum rd78 rd6 rd8 rd9 pro1 sy1 monopoly td3 td3mo tb303 mc202 drumtraks sp12 grind volcasample volcabeats volcabass volcanubass volcakeys volcafm volcakick volcadrum volcamodular boomchick)
    add_test(NAME omega-levels-${type} COMMAND omega-rack-tests levels ${type}) # every preset as loud as the next
    add_test(NAME omega-rates-${type} COMMAND omega-rack-tests rates ${type}) # and as loud at a low sample rate as at a high one
    set_tests_properties(omega-levels-${type} omega-rates-${type} PROPERTIES TIMEOUT 600)
endforeach()

# Random commands thrown at each instrument, sequencers too: see the top of the file.
juce_add_console_app(omega-random-tests PRODUCT_NAME "omega-random-tests")
target_sources(omega-random-tests PRIVATE Source/Tests/RandomTests.cpp)
target_include_directories(omega-random-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-random-tests PRIVATE omega-rack omega-core)
foreach(type dfam mother32 subharmonicon labyrinth sds3 minipops7 bmx lmdrum rd78 rd6 rd8 rd9 pro1 seq1601 bq10 sy1 rs9 monopoly td3 td3mo tb303 mc202 drumtraks sp12 grind volcasample volcabeats volcabass volcanubass volcakeys volcafm volcakick volcadrum volcamodular boomchick sq1 oxione sq64)
    add_test(NAME omega-random-${type} COMMAND omega-random-tests ${type})
    set_tests_properties(omega-random-${type} PROPERTIES TIMEOUT 600)
endforeach()

# The separate outputs of each instrument that has them, and the DAW's tempo on every panel: see the top of the file.
juce_add_console_app(omega-outputs-tests PRODUCT_NAME "omega-outputs-tests")
target_sources(omega-outputs-tests PRIVATE Source/Tests/OutputsTests.cpp)
target_include_directories(omega-outputs-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-outputs-tests PRIVATE omega-rack omega-core)
foreach(type dfam mother32 subharmonicon labyrinth sds3 minipops7 bmx lmdrum rd78 rd6 rd8 rd9 rs9 drumtraks sp12 volcasample volcabeats volcakick volcadrum boomchick td3 tb303 mc202 grind seq1601 bq10 sq1)
    add_test(NAME omega-outputs-${type} COMMAND omega-outputs-tests ${type})
    set_tests_properties(omega-outputs-${type} PROPERTIES TIMEOUT 600)
endforeach()

# Renders the rack window to a PNG (slots, cables, folds, size from the command line), as the
# instruments' preview programs do; not a test.
juce_add_console_app(omega-rack-preview PRODUCT_NAME "omega-rack-preview")
target_sources(omega-rack-preview PRIVATE Source/Tests/RackPreview.cpp)
target_include_directories(omega-rack-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-rack-preview PRIVATE omega-rack omega-core)
