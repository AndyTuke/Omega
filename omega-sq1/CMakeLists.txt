# Omega SQ-1: a small two-row step sequencer with no sound of its own, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-sq1
    PLUGIN_CODE Oa16
    CLAP_ID "com.transwarp.omega-sq1"   CLAP_FEATURES instrument note-effect
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT TRUE   INSTRUMENT)

# Unit tests for the engine: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-sq1-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Sq1Engine.cpp)
target_compile_features(omega-sq1-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-sq1-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, the notes it sends, the panel.
juce_add_console_app(omega-sq1-processor-tests PRODUCT_NAME "omega-sq1-processor-tests")
target_sources(omega-sq1-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-sq1-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sq1-processor-tests PRIVATE omega-sq1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-sq1-engine-tests omega-sq1-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-sq1-preview PRODUCT_NAME "omega-sq1-preview")
target_sources(omega-sq1-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-sq1-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-sq1-preview PRIVATE omega-sq1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
