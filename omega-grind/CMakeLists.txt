# Omega Grind: one digital oscillator with twenty-eight sounds, an analogue filter and a 32-step sequencer, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-grind
    PLUGIN_CODE Ogrd
    CLAP_ID "com.transwarp.omega-grind"   CLAP_FEATURES instrument synthesizer
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)
target_link_libraries(omega-grind-instrument INTERFACE plaits)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-grind-engine-tests Source/Tests/EngineTests.cpp Source/Audio/GrindEngine.cpp
    Source/Audio/MacroOscillator.cpp Source/Sequencer/GrindSequencer.cpp)
target_link_libraries(omega-grind-engine-tests PRIVATE plaits)
target_compile_features(omega-grind-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-grind-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved patterns, the presets' loudness.
juce_add_console_app(omega-grind-processor-tests PRODUCT_NAME "omega-grind-processor-tests")
target_sources(omega-grind-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-grind-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-grind-processor-tests PRIVATE omega-grind juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-grind-engine-tests omega-grind-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-grind-preview PRODUCT_NAME "omega-grind-preview")
target_sources(omega-grind-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-grind-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-grind-preview PRIVATE omega-grind juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
