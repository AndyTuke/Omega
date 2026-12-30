# Omega BC-5: five analogue-style drum voices and six tracks that go round by themselves, built on omega-core. The name people see is in product-names.json.
omega_add_plugin(omega-bc5
    PLUGIN_CODE Obc5
    CLAP_ID "com.transwarp.omega-bc5"   CLAP_FEATURES instrument drum-machine drum mono
    IS_SYNTH TRUE   NEEDS_MIDI_INPUT TRUE   NEEDS_MIDI_OUTPUT TRUE   INSTRUMENT)

# Unit tests for the engine with its sequencer: JUCE-free, so a plain executable (run with ctest).
add_executable(omega-bc5-engine-tests Source/Tests/EngineTests.cpp Source/Audio/Bc5Engine.cpp)
target_compile_features(omega-bc5-engine-tests PRIVATE cxx_std_20)
target_include_directories(omega-bc5-engine-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
    "${CMAKE_SOURCE_DIR}/omega-core")

# The processor driven as a host would: saved projects, choosing sequences, the notes it sends, the presets.
juce_add_console_app(omega-bc5-processor-tests PRODUCT_NAME "omega-bc5-processor-tests")
target_sources(omega-bc5-processor-tests PRIVATE Source/Tests/ProcessorTests.cpp)
target_include_directories(omega-bc5-processor-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-bc5-processor-tests PRIVATE omega-bc5 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

foreach(test omega-bc5-engine-tests omega-bc5-processor-tests)
    add_test(NAME ${test} COMMAND ${test})
    set_tests_properties(${test} PROPERTIES TIMEOUT 300) # a Debug assertion dialog must not hang ctest
endforeach()

# A small program that draws the editor to a PNG, so a layout change can be looked at without a host.
juce_add_console_app(omega-bc5-preview PRODUCT_NAME "omega-bc5-preview")
target_sources(omega-bc5-preview PRIVATE ${CMAKE_SOURCE_DIR}/omega-core/Tests/PanelPreviewMain.cpp)
target_include_directories(omega-bc5-preview PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${CMAKE_SOURCE_DIR}/omega-core")
target_link_libraries(omega-bc5-preview PRIVATE omega-bc5 juce::juce_audio_utils juce::juce_dsp
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
