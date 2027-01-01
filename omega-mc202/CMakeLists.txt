# Omega MC-202: the MicroComposer of 1983, a two-channel note sequencer with its own one-voice synthesizer, built on omega-core.
# The name people see is in product-names.json.
omega_add_plugin(omega-mc202
    PLUGIN_CODE O202
    CLAP_ID "com.transwarp.omega-mc202"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT TRUE   INSTRUMENT)

# Unit tests for the voice, the sequencer and its keys: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-mc202-engine-tests Source/Tests/EngineTests.cpp
    Source/Audio/Mc202Engine.cpp Source/Audio/Mc202Voice.cpp Source/Sequencer/Mc202Composer.cpp)
target_compile_features(omega-mc202-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-mc202-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved notes, the keys, the presets.
juce_add_console_app(omega-mc202-processor-tests PRODUCT_NAME "omega-mc202-processor-tests")
target_sources(omega-mc202-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-mc202-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-mc202-processor-tests PRIVATE omega-mc202 omega-core)

foreach(test omega-mc202-engine-tests omega-mc202-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-mc202-preview PRODUCT_NAME "omega-mc202-preview")
target_sources(omega-mc202-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-mc202-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-mc202-preview PRIVATE omega-mc202 omega-core)
