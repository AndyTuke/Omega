# Omega Pro-1: a one-voice synthesizer after one of 1981, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-pro1
    PLUGIN_CODE Opr1
    CLAP_ID "com.transwarp.omega-pro1"   CLAP_FEATURES instrument synthesizer mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its arpeggiator and sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-pro1-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Pro1Engine.cpp)
target_compile_features(omega-pro1-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-pro1-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved notes, the presets' loudness.
juce_add_console_app(omega-pro1-processor-tests PRODUCT_NAME "omega-pro1-processor-tests")
target_sources(omega-pro1-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-pro1-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-pro1-processor-tests PRIVATE omega-pro1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-pro1-engine-tests omega-pro1-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-pro1-preview PRODUCT_NAME "omega-pro1-preview")
target_sources(omega-pro1-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-pro1-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-pro1-preview PRIVATE omega-pro1 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
