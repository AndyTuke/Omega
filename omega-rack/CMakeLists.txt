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
    omega-grind-instrument
    omega-vsample-instrument
    omega-vbeats-instrument
    omega-vtrio-instrument
    omega-vtube-instrument
    omega-vkeys-instrument
    omega-vfm-instrument
    omega-vthump-instrument
    omega-vperc-instrument
    omega-vmodular-instrument
    omega-bc5-instrument
    omega-ab16-instrument
    omega-qg8-instrument)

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
    "${CMAKE_SOURCE_DIR}/omega-grind/Source"
    "${CMAKE_SOURCE_DIR}/omega-vsample/Source"
    "${CMAKE_SOURCE_DIR}/omega-vbeats/Source"
    "${CMAKE_SOURCE_DIR}/omega-vtrio/Source"
    "${CMAKE_SOURCE_DIR}/omega-vtube/Source"
    "${CMAKE_SOURCE_DIR}/omega-vkeys/Source"
    "${CMAKE_SOURCE_DIR}/omega-vfm/Source"
    "${CMAKE_SOURCE_DIR}/omega-vthump/Source"
    "${CMAKE_SOURCE_DIR}/omega-vperc/Source"
    "${CMAKE_SOURCE_DIR}/omega-vmodular/Source"
    "${CMAKE_SOURCE_DIR}/omega-bc5/Source"
    "${CMAKE_SOURCE_DIR}/omega-ab16/Source"
    "${CMAKE_SOURCE_DIR}/omega-qg8/Source")
target_link_libraries(omega-rack-tests PRIVATE omega-rack juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
foreach(part 1 2 3 4 5 6) # side by side: the slowest tests in Omega
    add_test(NAME omega-rack-tests-${part} COMMAND omega-rack-tests part ${part} 6)
    set_tests_properties(omega-rack-tests-${part} PROPERTIES TIMEOUT 600) # a Debug assertion dialog must not hang ctest
endforeach()
foreach(type dfam mother32 subharmonicon labyrinth sds3 minipops7 bmx lmdrum rd78 rd6 rd8 rd9 pro1 sy1 monopoly td3 td3mo grind vsample vbeats vtrio vtube vkeys vfm vthump vperc vmodular bc5)
    add_test(NAME omega-levels-${type} COMMAND omega-rack-tests levels ${type}) # every preset as loud as the next
    add_test(NAME omega-rates-${type} COMMAND omega-rack-tests rates ${type}) # and as loud at a low sample rate as at a high one
    set_tests_properties(omega-levels-${type} omega-rates-${type} PROPERTIES TIMEOUT 600)
endforeach()

# Renders the rack window to a PNG (slots, cables, folds, size from the command line), as the
# instruments' preview programs do; not a test.
juce_add_console_app(omega-rack-preview PRODUCT_NAME "omega-rack-preview")
target_sources(omega-rack-preview PRIVATE Source/Tests/RackPreview.cpp)
target_include_directories(omega-rack-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-rack-preview PRIVATE omega-rack juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
