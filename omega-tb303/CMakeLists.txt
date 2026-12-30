# Omega TB-303: the bass line synthesizer and sequencer of 1981, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-tb303
    PLUGIN_CODE Ot33
    CLAP_ID "com.transwarp.omega-tb303"   CLAP_FEATURES instrument synthesizer
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   INSTRUMENT)

# Unit tests for the original's voice: JUCE-free, so a plain executable (run with ctest). The sequencer's are with the TD-3.
add_executable(omega-tb303-engine-tests Source/Tests/EngineTests.cpp)
target_compile_features(omega-tb303-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-tb303-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: the song's position, saved patterns, the keys, the presets.
juce_add_console_app(omega-tb303-processor-tests PRODUCT_NAME "omega-tb303-processor-tests")
target_sources(omega-tb303-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-tb303-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-tb303-processor-tests PRIVATE omega-tb303 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-tb303-engine-tests omega-tb303-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-tb303-preview PRODUCT_NAME "omega-tb303-preview")
target_sources(omega-tb303-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-tb303-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-tb303-preview PRIVATE omega-tb303 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
